from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node
from ament_index_python.packages import get_package_share_directory
import os


def generate_launch_description():

    bringup_dir     = get_package_share_directory("amr_bringup")
    description_dir = get_package_share_directory("amr_description")

    map_file = os.path.join(bringup_dir, "maps", "office_map.yaml")

    amcl_params = os.path.join(bringup_dir, "config", "amcl.yaml")

    # RViz config lives in amr_description package
    rviz_config = os.path.join(description_dir, "rviz", "amr.rviz")

    # Spawn robot + Gazebo + clock bridge
    spawn_robot = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(bringup_dir, "launch", "spawn_amr.launch.py")
        )
    )

    # Bridges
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

    # Map server
    map_server = Node(
        package='nav2_map_server',
        executable='map_server',
        output='screen',
        parameters=[
            {'use_sim_time': True},
            {'yaml_filename': map_file}
        ]
    )

    # AMCL
    amcl = Node(
        package='nav2_amcl',
        executable='amcl',
        name='amcl',
        output='screen',
        parameters=[
            amcl_params,
            {'use_sim_time': True}
        ]
    )

    # Lifecycle manager
    lifecycle_manager = Node(
        package='nav2_lifecycle_manager',
        executable='lifecycle_manager',
        name='lifecycle_manager_localization',
        output='screen',
        parameters=[
            {'use_sim_time': True},
            {'autostart': True},
            {'node_names': ['map_server', 'amcl']}
        ]
    )

    # RViz — config is in amr_description
    rviz = Node(
        package='rviz2',
        executable='rviz2',
        name='rviz2',
        arguments=['-d', rviz_config],
        parameters=[{'use_sim_time': True}],
        output='screen'
    )

    return LaunchDescription([
        spawn_robot,
        scan_bridge,
        odom_relay,
        map_server,
        amcl,
        lifecycle_manager,
        rviz
    ])