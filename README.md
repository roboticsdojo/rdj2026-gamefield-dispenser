# Gamefield Loading / Dispensing Station

Automatic loading station for the Robotics Dojo 2026 gamefield. It dispenses game
pieces to the required location during play. The central gamefield software controls
it through **ROS 2**, and an **Arduino Mega** connected to the gamefield Raspberry Pi
drives the three servos.

## How it works

```
 gamefield software                Raspberry Pi                         Arduino Mega
┌──────────────────┐   ROS 2   ┌─────────────────────┐   USB serial  ┌──────────────────┐
│ action / services│ ────────► │ loading_station node│ ────────────► │ loadingStation   │──► 3 servos
│ topics (state)   │ ◄──────── │ (Python, pyserial)  │ ◄──────────── │ firmware         │    (3 stations)
└──────────────────┘           └─────────────────────┘  115200 baud  └──────────────────┘
```

- There are **3 stations**, one servo each. Each station holds **3 pieces** (compartments).
- One command moves a servo to its next compartment angle, which pushes one piece into
  the hole below. After the last compartment the servo returns to its start angle.
- The ROS 2 node turns dispense requests into serial commands, tracks how many pieces
  are left, and publishes the station state.

## Repository layout

```
.
├── README.md                          this file
├── LICENSE
└── loading_zone_ws/                   ROS 2 workspace  → loading_zone_ws/README.md
    ├── loading_firmware/
    │   └── loadingStation/            Arduino Mega sketch  → loading_firmware/loadingStation/README.md
    ├── src/
    │   ├── loading_station/           ROS 2 node (ament_python)  → src/loading_station/README.md
    │   └── loading_station_interfaces/  action + message (ament_cmake)  → src/loading_station_interfaces/README.md
    └── udev/                          stable /dev/loading_station name  → udev/README.md
```

## Requirements

| Item | Notes |
|---|---|
| Raspberry Pi | Ubuntu with **ROS 2 Jazzy** (developed and tested on Jazzy) |
| Arduino Mega 2560 | USB cable to the Pi |
| 3 servos | **Own 5 V supply** (e.g. buck converter), ground tied to the Mega's GND |
| Python package | `python3-serial` (pyserial) |
| Arduino libraries | `Servo` (bundled with the Arduino IDE) |

> **Power:** do not power the servos from the Mega's 5 V pin or the USB port. A moving
> servo can brown out the board and drop the USB connection.

## Quick start

**1. Flash the firmware.** Open `loading_zone_ws/loading_firmware/loadingStation/loadingStation.ino`
in the Arduino IDE, select *Arduino Mega 2560* and upload. Tune angles first if needed
(see the firmware README).

**2. Install the udev rule** so the board is always `/dev/loading_station`
(see `loading_zone_ws/udev/README.md`; the rule must be edited for your board first).

**3. Build the workspace.**

```bash
cd loading_zone_ws
sudo apt install python3-serial
colcon build --symlink-install
source install/setup.bash
```

**4. Run the node.** Start **exactly one** copy.

```bash
ros2 launch loading_station loading_station.launch.py
# different port:  ros2 launch loading_station loading_station.launch.py serial_port:=/dev/ttyUSB0
```

**5. Dispense a piece** (from a second terminal, after `source install/setup.bash`).

```bash
ros2 action send_goal /gamefield/loading_station/dispense \
  loading_station_interfaces/action/Dispense "{station_id: 1, count: 1}" --feedback
```

## ROS 2 interface

All names are under `/gamefield/loading_station`.

| Name | Type | Purpose |
|---|---|---|
| `dispense` | action `loading_station_interfaces/action/Dispense` | Dispense `count` pieces from station `station_id` (1–3), with feedback |
| `enable` | service `std_srvs/srv/SetBool` | `data: false` disables the station, `data: true` enables it |
| `home` | service `std_srvs/srv/Trigger` | Move all servos to their start angle and restore the piece count |
| `reset` | service `std_srvs/srv/Trigger` | Abort any dispense, clear errors, reconnect if needed, then home |
| `state` | topic `std_msgs/msg/String` | `DISCONNECTED`, `ERROR`, `HOMING`, `DISPENSING`, `DISABLED` or `IDLE` |
| `status` | topic `loading_station_interfaces/msg/StationStatus` | Enabled, serial connected, state, pieces remaining per station, last message |

Details: `loading_zone_ws/src/loading_station/README.md`.

## Testing

1. **Arduino alone:** `picocom -b 115200 --omap crlf --imap lfcrlf --echo /dev/loading_station`,
   then type `q` and check for `STEP q 1 <angle>` (see the firmware README).
2. **Node with no Arduino:** `ros2 topic echo --once /gamefield/loading_station/state` shows `DISCONNECTED`.
3. **Full chain:** run the dispense goal above and check `success: true` and the
   `remaining` list in `/gamefield/loading_station/status`.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| `more than one action server`, `no reply from firmware`, `no READY banner` | Two copies of the node (or picocom) share the serial port. Run `pgrep -af loading_station` and stop the extra one. |
| USB drops (`read zero bytes from port`) when a servo moves | Servos powered from the Mega/USB. Use a separate 5 V supply. |
| `/dev/loading_station` missing | udev rule not installed or its USB IDs/port path don't match. See `udev/README.md`. |
| `permission denied` on the port | Add your user to `dialout`: `sudo usermod -aG dialout $USER`, then log out and in. |
| Goal refused: `has 0 piece(s) left` | All compartments used. Refill, then call `home` or `reset`. |

## Known limitations

- The firmware has no `PING`/`STATUS` command, so "serial connected" only means the port is open.
- Piece counts are tracked by the node and assume the station is refilled whenever you
  call `home`/`reset` or the Arduino reboots.

## License

See [LICENSE](LICENSE).