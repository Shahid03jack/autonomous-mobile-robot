from launch import LaunchDescription
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os
import xacro  


def generate_launch_description():

    pkg_path = get_package_share_directory('amr_description')
    xacro_file = os.path.join(pkg_path, 'urdf', 'amr.urdf.xacro')

    with open(xacro_file, 'r') as f:
        robot_description = xacro.process_file(xacro_file).toxml()

    rviz_config = os.path.join(pkg_path, 'rviz', 'amr.rviz')
    rviz_args = ['-d', rviz_config] if os.path.exists(rviz_config) else []

    return LaunchDescription([

        # Publishes robot URDF to /robot_description topic
        Node(
            package='robot_state_publisher',
            executable='robot_state_publisher',
            name='robot_state_publisher',
            output='screen',
            parameters=[{
                'robot_description': robot_description,
                'use_sim_time': False,
            }]
        ),

        Node(
            package='joint_state_publisher',
            executable='joint_state_publisher',
            name='joint_state_publisher',
            output='screen',
        ),

        Node(
            package='rviz2',
            executable='rviz2',
            name='rviz2',
            output='screen',
            arguments=rviz_args,
        )
    ])