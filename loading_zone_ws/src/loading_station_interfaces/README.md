# loading_station_interfaces

Custom ROS 2 interfaces (`ament_cmake`) for the loading station. They live in their own
package so other software (for example the central gamefield software) can depend on
them without pulling in the node.

```
loading_station_interfaces/
├── action/Dispense.action
├── msg/StationStatus.msg
├── CMakeLists.txt
└── package.xml
```

## `action/Dispense.action`

```
# Goal
uint8 station_id        # 1..3 (servo 1..3 on the Arduino)
uint8 count             # pieces to dispense; 0 is treated as 1
---
# Result
bool success
uint8 pieces_dispensed
string message
---
# Feedback
string current_operation
uint8 pieces_dispensed
string mechanism_state  # DISCONNECTED | ERROR | HOMING | DISPENSING | DISABLED | IDLE
```

## `msg/StationStatus.msg`

```
builtin_interfaces/Time stamp
bool enabled
bool serial_connected
string state            # same value as /gamefield/loading_station/state
uint8[] remaining       # pieces left per station, index 0 = station 1
string last_message     # last error or operation message
```

`remaining` reads 255 for every station when piece counting is off (`capacity: 0`).

## Build and inspect

```bash
cd loading_zone_ws
colcon build --symlink-install --packages-select loading_station_interfaces
source install/setup.bash
ros2 interface show loading_station_interfaces/action/Dispense
ros2 interface show loading_station_interfaces/msg/StationStatus
```

Interface file names must start with a capital letter (`Dispense.action`, not
`dispense.action`), otherwise the build fails.

## Using it from another package

Add to the other package's `package.xml`:

```xml
<depend>loading_station_interfaces</depend>
```

Python client sketch:

```python
from rclpy.action import ActionClient
from loading_station_interfaces.action import Dispense

client = ActionClient(node, Dispense, '/gamefield/loading_station/dispense')
goal = Dispense.Goal()
goal.station_id = 1
goal.count = 1
future = client.send_goal_async(goal)
```