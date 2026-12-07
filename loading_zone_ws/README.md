# loading_zone_ws

ROS 2 workspace for the gamefield loading station: Arduino firmware, two ROS 2 packages
and the udev rule.

| Folder | Contents | Docs |
|---|---|---|
| `loading_firmware/loadingStation/` | Arduino Mega sketch (servo control + serial protocol) | [README](loading_firmware/loadingStation/README.md) |
| `src/loading_station/` | ROS 2 node, launch file and parameters (`ament_python`) | [README](src/loading_station/README.md) |
| `src/loading_station_interfaces/` | `Dispense` action and `StationStatus` message (`ament_cmake`) | [README](src/loading_station_interfaces/README.md) |
| `udev/` | Rule that creates `/dev/loading_station` | [README](udev/README.md) |

`loading_firmware/` is not a ROS package, so `colcon` ignores it.

## Build

```bash
cd loading_zone_ws
sudo apt install python3-serial
colcon build --symlink-install
source install/setup.bash
```

Always build with the same flags. Mixing `--symlink-install` with a plain build leaves
conflicting files in `build/`. If a build fails with a symlink error:

```bash
rm -rf build install log
colcon build --symlink-install
```

Build only one package:

```bash
colcon build --symlink-install --packages-select loading_station
```

The interfaces package must be built before the node package. A full `colcon build`
handles the order. With `--packages-select`, build `loading_station_interfaces` first.

## Run

```bash
source install/setup.bash
ros2 launch loading_station loading_station.launch.py
```

Run **only one** copy of the node. Two copies fight over the serial port.

## Check the installation

```bash
ros2 interface show loading_station_interfaces/action/Dispense
ros2 interface show loading_station_interfaces/msg/StationStatus
ros2 pkg executables loading_station        # loading_station loading_station_node
```

## Git

Do not commit the build output. Add these lines to `.gitignore`:

```
build/
install/
log/
```