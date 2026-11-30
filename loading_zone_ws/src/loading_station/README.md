# loading_station

ROS 2 (`ament_python`) node that connects the gamefield software to the loading station
Arduino over USB serial. It exposes an action, services and topics, keeps track of the
pieces left in each station, and reconnects automatically if the Arduino is unplugged.

```
loading_station/
├── config/loading_station.yaml            parameters
├── launch/loading_station.launch.py       starts the node with the yaml
├── loading_station/
│   ├── loading_station_node.py            ROS interface and station logic
│   └── serial_link.py                     pyserial wrapper (reader thread, line queue)
├── resource/ package.xml setup.py setup.cfg
└── test/                                  ament lint tests (colcon test)
```

Depends on `rclpy`, `std_msgs`, `std_srvs`, `loading_station_interfaces` and `python3-serial`.

## Run

```bash
ros2 launch loading_station loading_station.launch.py
ros2 launch loading_station loading_station.launch.py serial_port:=/dev/ttyUSB0
```

Run **one** copy only. On start the node opens the port (which resets the Mega), waits
for the `READY loadingStation` banner, and homes all servos (`home_on_connect`).

## Interface (all under `/gamefield/loading_station`)

### Action `dispense` (`loading_station_interfaces/action/Dispense`)

| Field | Meaning |
|---|---|
| goal `station_id` | Station 1–3 |
| goal `count` | Pieces to dispense (0 is treated as 1) |
| feedback `current_operation`, `pieces_dispensed`, `mechanism_state` | Progress of the goal |
| result `success`, `pieces_dispensed`, `message` | Outcome |

```bash
ros2 action send_goal /gamefield/loading_station/dispense \
  loading_station_interfaces/action/Dispense "{station_id: 2, count: 2}" --feedback
```

A goal is aborted (with a reason in `message`) when: the station is disabled, the serial
port is not connected, another operation is running, the station has fewer pieces than
requested, the `station_id` is invalid, or the firmware does not answer. Cancelling a goal
stops it after the current piece.

### Services

| Service | Type | Behaviour |
|---|---|---|
| `enable` | `std_srvs/srv/SetBool` | `data: false` disables the station (a running dispense stops after the current piece) |
| `home` | `std_srvs/srv/Trigger` | Servos to their start angle; piece counts back to full. Fails if serial is down or the station is busy. |
| `reset` | `std_srvs/srv/Trigger` | Aborts any dispense, clears the error, reopens the port if needed, then homes |

```bash
ros2 service call /gamefield/loading_station/enable std_srvs/srv/SetBool "{data: false}"
ros2 service call /gamefield/loading_station/home std_srvs/srv/Trigger
ros2 service call /gamefield/loading_station/reset std_srvs/srv/Trigger
```

### Topics (latched, published at `status_rate_hz`)

| Topic | Type | Content |
|---|---|---|
| `state` | `std_msgs/msg/String` | One of the states below |
| `status` | `loading_station_interfaces/msg/StationStatus` | `enabled`, `serial_connected`, `state`, `remaining[]`, `last_message` |

| State | Meaning |
|---|---|
| `DISCONNECTED` | Serial port not open (the node retries every `reconnect_period_s`) |
| `ERROR` | The last operation failed; call `reset` or `home` to clear |
| `HOMING` | Homing in progress |
| `DISPENSING` | A dispense goal is running |
| `DISABLED` | Disabled with the `enable` service |
| `IDLE` | Ready |

## Piece counting

`capacity` pieces per station (default 3, must equal `SERVO_NUM_STEPS` in the firmware
`config.h`). Each dispensed piece lowers `remaining`. When a station reaches 0, goals for
it are refused until you refill it and call `home` or `reset`. The counts also return to
full when the Arduino reboots (for example after reconnecting). Set `capacity: 0` to turn
counting off; `remaining` then reads 255.

## Parameters (`config/loading_station.yaml`)

| Parameter | Default | Meaning |
|---|---|---|
| `serial_port` | `/dev/loading_station` | Serial device (udev symlink) |
| `baud` | 115200 | Must match the firmware |
| `station_letters` | `["q","w","e"]` | Firmware command letter for station 1, 2, 3 |
| `capacity` | 3 | Pieces per station; `0` = not tracked |
| `settle_s` | 1.0 | Pause after each move so the piece can drop |
| `inter_piece_delay_s` | 0.3 | Pause between pieces in a multi-piece goal |
| `step_timeout_s` | 2.0 | Wait for the firmware reply to a command |
| `reset_timeout_s` | 3.0 | Wait for `RESET` after the last compartment; must exceed `SERVO_RESET_DELAY_MS` in the firmware |
| `home_settle_s` | 1.0 | Pause after homing |
| `boot_timeout_s` | 5.0 | Wait for the `READY` banner after opening the port |
| `busy_retries` | 5 | Retries when the firmware answers `ERR BUSY` |
| `home_on_connect` | true | Home all servos after connecting |
| `start_enabled` | true | Start in the enabled state |
| `reconnect_period_s` | 2.0 | Interval between reconnect attempts |
| `status_rate_hz` | 2.0 | Publish rate of `state` and `status` |

Servo angles (start angle and compartment angles) are **not** set here. They live in the
firmware `config.h`, and homing sends `<letter>h` so nothing has to match in two places.

## Common failure messages

| `message` | Cause |
|---|---|
| `station is disabled` | Call `enable` with `data: true` |
| `serial not connected` | Arduino unplugged, wrong port, or the port is held by another program |
| `station busy` | Another goal, `home` or `reset` is running |
| `station N has X piece(s) left, Y requested; refill, then call home/reset` | Not enough pieces |
| `no reply from firmware for 'q'` | Firmware not running, wrong baud rate, or two programs share the port |
| `last compartment reached but no RESET from 'q'` | `reset_timeout_s` too short, or the Arduino rebooted |