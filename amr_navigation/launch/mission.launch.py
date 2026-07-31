from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os


def generate_launch_description():

    pkg = get_package_share_directory('amr_navigation')

    waypoints_config = os.path.join(
        pkg,
        'config',
        'waypoints.yaml'
    )

    loop_arg = DeclareLaunchArgument(
        'loop_mission',
        default_value='true',
        description='Loop the mission continuously (true/false)'
    )

    pause_arg = DeclareLaunchArgument(
        'waypoint_pause_sec',
        default_value='2.0',
        description='Seconds to pause at each waypoint'
    )

    retries_arg = DeclareLaunchArgument(
        'max_retries',
        default_value='3',
        description='Max retries per waypoint before skipping'
    )

    mission_node = Node(
        package='amr_navigation',
        executable='mission_manager',
        name='mission_manager',
        output='screen',
        parameters=[
            waypoints_config,
            {
                'use_sim_time':       True,
                'loop_mission':       LaunchConfiguration('loop_mission'),
                'waypoint_pause_sec': LaunchConfiguration('waypoint_pause_sec'),
                'max_retries':        LaunchConfiguration('max_retries'),
            }
        ]
    )

    return LaunchDescription([
        loop_arg,
        pause_arg,
        retries_arg,
        mission_node
    ])