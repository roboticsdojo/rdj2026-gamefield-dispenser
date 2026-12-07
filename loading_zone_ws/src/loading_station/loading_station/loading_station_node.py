"""ROS 2 bridge for the gamefield loading / dispensing station.

Interface (all under /gamefield/loading_station):
  action   dispense   loading_station_interfaces/action/Dispense
  service  enable     std_srvs/srv/SetBool   (data=true enable, false disable)
  service  home       std_srvs/srv/Trigger   (servos to home, counters to 0)
  service  reset      std_srvs/srv/Trigger   (abort, clear error, reconnect, home)
  topic    state      std_msgs/msg/String
  topic    status     loading_station_interfaces/msg/StationStatus

Arduino protocol: 'q' / 'w' / 'e' = move station 1/2/3 to its next compartment
angle (reply 'STEP q <n> <angle>'; after the last one the firmware returns to the
start angle by itself and sends 'RESET q <angle>'),
'qh' = go to the start angle and reset the step counter (used for homing; the
angles themselves are tuned in the firmware config.h).
"""
import threading
import time

import rclpy
from rclpy.action import ActionServer, CancelResponse, GoalResponse
from rclpy.callback_groups import MutuallyExclusiveCallbackGroup, ReentrantCallbackGroup
from rclpy.executors import MultiThreadedExecutor
from rclpy.node import Node
from rclpy.qos import DurabilityPolicy, HistoryPolicy, QoSProfile, ReliabilityPolicy
from std_msgs.msg import String
from std_srvs.srv import SetBool, Trigger

from loading_station.serial_link import SerialLink
from loading_station_interfaces.action import Dispense
from loading_station_interfaces.msg import StationStatus

BASE = '/gamefield/loading_station'


class LoadingStationNode(Node):
    def __init__(self):
        super().__init__('loading_station')

        defaults = {
            'serial_port': '/dev/ttyACM0',
            'baud': 115200,
            'station_letters': ['q', 'w', 'e'],
            'capacity': 3,
            'settle_s': 1.0,
            'inter_piece_delay_s': 0.3,
            'step_timeout_s': 2.0,
            'reset_timeout_s': 3.0,
            'home_settle_s': 1.0,
            'boot_timeout_s': 5.0,
            'busy_retries': 5,
            'home_on_connect': True,
            'start_enabled': True,
            'reconnect_period_s': 2.0,
            'status_rate_hz': 2.0,
        }
        for name, value in defaults.items():
            self.declare_parameter(name, value)
        p = lambda n: self.get_parameter(n).value  # noqa: E731

        self._letters = [str(c).lower() for c in p('station_letters')]
        self._capacity = int(p('capacity'))
        self._settle = float(p('settle_s'))
        self._inter_piece = float(p('inter_piece_delay_s'))
        self._step_timeout = float(p('step_timeout_s'))
        self._reset_timeout = float(p('reset_timeout_s'))
        self._home_settle = float(p('home_settle_s'))
        self._boot_timeout = float(p('boot_timeout_s'))
        self._busy_retries = int(p('busy_retries'))
        self._home_on_connect = bool(p('home_on_connect'))
        self._port = str(p('serial_port'))

        # ---- station bookkeeping
        n = len(self._letters)
        self._enabled = bool(p('start_enabled'))
        self._busy = None            # None | 'HOMING' | 'DISPENSING'
        self._error = ''
        self._last_message = ''
        self._dispensed = [0] * n    # pieces dispensed since last home/reset
        self._op_lock = threading.Lock()
        self._abort = threading.Event()

        self._link = SerialLink(self._port, int(p('baud')), self.get_logger())

        # ---- callback groups (blocking serial work must not stall the rest)
        self._cb_ops = ReentrantCallbackGroup()
        self._cb_conn = MutuallyExclusiveCallbackGroup()
        self._cb_pub = MutuallyExclusiveCallbackGroup()

        # ---- topics (latched so late subscribers get the last value)
        latched = QoSProfile(
            depth=1,
            history=HistoryPolicy.KEEP_LAST,
            reliability=ReliabilityPolicy.RELIABLE,
            durability=DurabilityPolicy.TRANSIENT_LOCAL)
        self._state_pub = self.create_publisher(String, f'{BASE}/state', latched)
        self._status_pub = self.create_publisher(StationStatus, f'{BASE}/status', latched)

        # ---- services
        self.create_service(SetBool, f'{BASE}/enable', self._enable_cb,
                            callback_group=self._cb_ops)
        self.create_service(Trigger, f'{BASE}/home', self._home_cb,
                            callback_group=self._cb_ops)
        self.create_service(Trigger, f'{BASE}/reset', self._reset_cb,
                            callback_group=self._cb_ops)

        # ---- action
        self._action = ActionServer(
            self, Dispense, f'{BASE}/dispense',
            execute_callback=self._execute,
            goal_callback=lambda goal: GoalResponse.ACCEPT,
            cancel_callback=lambda goal: CancelResponse.ACCEPT,
            callback_group=self._cb_ops)

        # ---- timers
        self.create_timer(float(p('reconnect_period_s')), self._connect_tick,
                          callback_group=self._cb_conn)
        self.create_timer(1.0 / float(p('status_rate_hz')), self._publish,
                          callback_group=self._cb_pub)

        self.get_logger().info(f'loading station up, serial port {self._port}')

    # ------------------------------------------------------------- state
    def _state(self) -> str:
        if not self._link.is_open:
            return 'DISCONNECTED'
        if self._error:
            return 'ERROR'
        if self._busy:
            return self._busy
        if not self._enabled:
            return 'DISABLED'
        return 'IDLE'

    def _remaining(self, idx: int) -> int:
        # capacity 0 = pieces are not tracked; 255 means "not tracked"
        if self._capacity <= 0:
            return 255
        return max(0, self._capacity - self._dispensed[idx])

    def _publish(self):
        state = self._state()
        self._state_pub.publish(String(data=state))

        msg = StationStatus()
        msg.stamp = self.get_clock().now().to_msg()
        msg.enabled = self._enabled
        msg.serial_connected = self._link.is_open
        msg.state = state
        msg.remaining = [self._remaining(i) for i in range(len(self._letters))]
        msg.last_message = self._error or self._last_message
        self._status_pub.publish(msg)

    # -------------------------------------------------------- connection
    def _connect_tick(self):
        if self._link.is_open:
            return
        if not self._link.open(self._boot_timeout):
            return
        self.get_logger().info(f'serial connected on {self._port}')
        # the Arduino rebooted, so its step counters are back at zero
        self._dispensed = [0] * len(self._letters)
        self._error = ''
        if self._home_on_connect:
            with self._op_lock:
                ok, msg = self._do_home()
            if not ok:
                self._error = msg

    # ------------------------------------------------------ serial helpers
    def _command(self, text, match, timeout):
        self._link.flush_rx()
        if not self._link.send(text):
            return None
        return self._link.wait_for(match, timeout)

    def _do_home(self):
        """Caller must hold _op_lock."""
        self._busy = 'HOMING'
        try:
            for letter in self._letters:
                reply = self._command(
                    f'{letter}h',
                    lambda l, c=letter: l.startswith(f'HOME {c} ') or l.startswith('ERR'),
                    self._step_timeout)
                if reply is None:
                    return False, f"no reply while homing station '{letter}'"
                if reply.startswith('ERR'):
                    return False, f"firmware error while homing '{letter}': {reply}"
            time.sleep(self._home_settle)
            self._dispensed = [0] * len(self._letters)
            self._error = ''
            self._last_message = 'homed'
            return True, 'homed'
        finally:
            self._busy = None

    def _dispense_one(self, idx):
        """Step one station to its next compartment. Caller holds _op_lock."""
        letter = self._letters[idx]
        reply = None
        for _ in range(self._busy_retries + 1):
            reply = self._command(
                letter,
                lambda l, c=letter: l.startswith(f'STEP {c} ') or l.startswith('ERR'),
                self._step_timeout)
            if reply is None:
                return False, f"no reply from firmware for '{letter}'"
            if reply.startswith('ERR BUSY'):
                time.sleep(0.3)
                continue
            break
        if reply is None or not reply.startswith('STEP'):
            return False, f"firmware error for '{letter}': {reply}"

        try:
            step = int(reply.split()[2])
        except (IndexError, ValueError):
            return False, f'could not parse firmware reply: {reply}'

        if self._capacity > 0 and step != self._dispensed[idx] + 1:
            self.get_logger().warning(
                f'station {idx + 1}: firmware step {step} but expected '
                f'{self._dispensed[idx] + 1}; trusting firmware')
        self._dispensed[idx] = step

        time.sleep(self._settle)  # let the piece drop

        if self._capacity > 0 and step >= self._capacity:
            done = self._link.wait_for(
                lambda l, c=letter: l.startswith(f'RESET {c}'), self._reset_timeout)
            if done is None:
                return False, f"last compartment reached but no RESET from '{letter}'"
        return True, 'ok'

    # ---------------------------------------------------------- services
    def _enable_cb(self, req, resp):
        self._enabled = bool(req.data)
        resp.success = True
        resp.message = 'station enabled' if self._enabled else 'station disabled'
        self._last_message = resp.message
        self.get_logger().info(resp.message)
        return resp

    def _home_cb(self, req, resp):
        if not self._link.is_open:
            resp.success, resp.message = False, 'serial not connected'
            return resp
        if not self._op_lock.acquire(blocking=False):
            resp.success, resp.message = False, 'station busy'
            return resp
        try:
            resp.success, resp.message = self._do_home()
            if not resp.success:
                self._error = resp.message
        finally:
            self._op_lock.release()
        return resp

    def _reset_cb(self, req, resp):
        self._abort.set()  # stop any running dispense at the next step
        if not self._op_lock.acquire(timeout=10.0):
            resp.success = False
            resp.message = 'timed out waiting for the active operation to stop'
            return resp
        try:
            self._abort.clear()
            self._error = ''
            if not self._link.is_open and not self._link.open(self._boot_timeout):
                resp.success, resp.message = False, 'serial not connected'
                return resp
            resp.success, resp.message = self._do_home()
            if not resp.success:
                self._error = resp.message
        finally:
            self._op_lock.release()
        return resp

    # ------------------------------------------------------------ action
    def _execute(self, goal_handle):
        req = goal_handle.request
        idx = int(req.station_id) - 1
        count = int(req.count) or 1
        done = 0

        def feedback(op):
            fb = Dispense.Feedback()
            fb.current_operation = op
            fb.pieces_dispensed = done
            fb.mechanism_state = self._state()
            goal_handle.publish_feedback(fb)

        def finish(success, msg, how='abort'):
            res = Dispense.Result()
            res.success = success
            res.pieces_dispensed = done
            res.message = msg
            self._last_message = msg
            if success:
                goal_handle.succeed()
            elif how == 'cancel':
                goal_handle.canceled()
            else:
                self.get_logger().warning(msg)
                goal_handle.abort()
            return res

        # ---- pre-checks
        if not 0 <= idx < len(self._letters):
            return finish(False, f'invalid station_id {req.station_id}')
        if not self._enabled:
            return finish(False, 'station is disabled')
        if not self._link.is_open:
            return finish(False, 'serial not connected')
        if self._capacity > 0 and self._remaining(idx) < count:
            return finish(False, f'station {idx + 1} has {self._remaining(idx)} piece(s) '
                                 f'left, {count} requested; refill, then call home/reset')
        if not self._op_lock.acquire(blocking=False):
            return finish(False, 'station busy')

        # ---- run
        try:
            self._busy = 'DISPENSING'
            for i in range(count):
                if goal_handle.is_cancel_requested:
                    return finish(False, 'canceled', how='cancel')
                if self._abort.is_set():
                    return finish(False, 'aborted by reset')
                if not self._enabled:
                    return finish(False, 'station disabled during dispense')

                feedback(f'station {idx + 1}: moving to compartment '
                         f'{self._dispensed[idx] + 1} ({i + 1}/{count})')
                ok, msg = self._dispense_one(idx)
                if not ok:
                    self._error = msg
                    return finish(False, msg)
                done += 1
                feedback(f'station {idx + 1}: piece {done}/{count} dispensed')

                if i < count - 1:
                    time.sleep(self._inter_piece)

            return finish(True, f'dispensed {done} piece(s) from station {idx + 1}')
        finally:
            self._busy = None
            self._op_lock.release()

    def destroy_node(self):
        self._link.close()
        super().destroy_node()


def main(args=None):
    rclpy.init(args=args)
    node = LoadingStationNode()
    executor = MultiThreadedExecutor(num_threads=6)
    executor.add_node(node)
    try:
        executor.spin()
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.try_shutdown()


if __name__ == '__main__':
    main()