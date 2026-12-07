import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    config = os.path.join(
        get_package_share_directory('loading_station'), 'config', 'loading_station.yaml')

    return LaunchDescription([
        # Default is the udev symlink; override with serial_port:=/dev/ttyUSB0 if needed
        DeclareLaunchArgument('serial_port', default_value='/dev/loading_station'),
        Node(
            package='loading_station',
            executable='loading_station_node',
            name='loading_station',
            output='screen',
            parameters=[config, {'serial_port': LaunchConfiguration('serial_port')}],
        ),
    ])

#   ros2 interface show loading_station_interfaces/action/Dispense
#   ros2 pkg executables loading_station 
#   picocom -b 115200 --omap crlf --imap lfcrlf --echo /dev/loading_station


#   ros2 launch loading_station loading_station.launch.py

#   ros2 topic echo /gamefield/loading_station/status
#   ros2 action send_goal /gamefield/loading_station/dispense \
#  loading_station_interfaces/action/Dispense "{station_id: 1, count: 1}" --feedback