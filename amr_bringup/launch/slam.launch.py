from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, ExecuteProcess
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node

from ament_index_python.packages import get_package_share_directory

import os


def generate_launch_description():

    pkg_bringup = get_package_share_directory("amr_bringup")

    slam_params = os.path.join(
        pkg_bringup,
        "config",
        "slam.yaml"
    )

    spawn_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(
                pkg_bringup,
                "launch",
                "spawn_amr.launch.py"
            )
        )
    )

    scan_bridge = Node(
        package='ros_gz_bridge',
        executable='parameter_bridge',
        arguments=['/scan@sensor_msgs/msg/LaserScan[gz.msgs.LaserScan'],
        parameters=[{'use_sim_time': True}],
        output='screen'
    )

    odom_relay = Node(
        package='topic_tools',
        executable='relay',
        arguments=['/diff_drive_controller/odom', '/odom'],
        parameters=[{'use_sim_time': True}],
        output='screen'
    )

    slam_toolbox = Node(
        package='slam_toolbox',
        executable='async_slam_toolbox_node',
        name='slam_toolbox',
        output='screen',
        parameters=[
            slam_params,
            {'use_sim_time': True}
        ]
    )

    activate_slam = ExecuteProcess(
        cmd=[
            'bash', '-c',
            (
                # Wait until the node exists
                'until ros2 lifecycle get /slam_toolbox 2>/dev/null | '
                'grep -q unconfigured; do sleep 1; done && '
                # Configure it
                'ros2 lifecycle set /slam_toolbox configure && '
                'sleep 2 && '
                # Activate it
                'ros2 lifecycle set /slam_toolbox activate'
            )
        ],
        output='screen'
    )

    return LaunchDescription([
        spawn_launch,
        scan_bridge,
        odom_relay,
        slam_toolbox,
        activate_slam
    ])