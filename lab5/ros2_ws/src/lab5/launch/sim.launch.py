"""TurtleBot3 in Gazebo Sim with an explicit ros_gz_bridge.

Starts the Gazebo server, optionally the GUI, spawns the robot and bridges
/cmd_vel, /odom, /joint_states, /tf and /clock using config/bridge.yaml.

The server runs as the ros_gz_sim `gzserver` node rather than through
gz_sim.launch.py, which wraps `gz sim` in a shell: on Ctrl+C launch would
only stop the shell, and a slow-to-exit server could be left running.

    ros2 launch lab5 sim.launch.py                                  # with GUI
    ros2 launch lab5 sim.launch.py gui:=false                       # headless
    ros2 launch lab5 sim.launch.py gui:=false test_drive:=true      # headless test

With test_drive:=true the drive_test node runs once the robot is ready and the
whole launch shuts down when it finishes; look for PASS or AssertionError in
its output.
"""

import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import (AppendEnvironmentVariable, DeclareLaunchArgument,
                            ExecuteProcess, IncludeLaunchDescription, Shutdown)
from launch.conditions import IfCondition
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from ros_gz_sim.actions import GzServer


def generate_launch_description():
    lab5_share = get_package_share_directory('lab5')
    tb3_share = get_package_share_directory('turtlebot3_gazebo')

    model = os.environ.get('TURTLEBOT3_MODEL', 'burger')
    model_sdf = os.path.join(tb3_share, 'models', f'turtlebot3_{model}', 'model.sdf')

    gui = LaunchConfiguration('gui')
    test_drive = LaunchConfiguration('test_drive')

    declare_args = [
        DeclareLaunchArgument(
            'gui', default_value='true',
            description='Start the Gazebo GUI; false runs the server headless'),
        DeclareLaunchArgument(
            'test_drive', default_value='false',
            description='Run drive_test, then shut the simulation down'),
    ]

    resource_path = AppendEnvironmentVariable(
        'GZ_SIM_RESOURCE_PATH', os.path.join(tb3_share, 'models'))

    world = os.path.join(tb3_share, 'worlds', 'turtlebot3_world.world')

    gz_server = GzServer(world_sdf_file=world, verbosity_level='2')

    gz_gui = ExecuteProcess(
        cmd=['gz', 'sim', '-g', '-v2'],
        output='screen',
        on_exit=Shutdown(),
        condition=IfCondition(gui))

    spawn_robot = Node(
        package='ros_gz_sim',
        executable='create',
        arguments=[
            '-name', model,
            '-file', model_sdf,
            '-x', '-2.0',
            '-y', '-0.5',
            '-z', '0.01',
        ],
        output='screen')

    robot_state_publisher = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(
            os.path.join(tb3_share, 'launch', 'robot_state_publisher.launch.py')),
        launch_arguments={'use_sim_time': 'true'}.items())

    bridge = Node(
        package='ros_gz_bridge',
        executable='parameter_bridge',
        parameters=[{
            'config_file': os.path.join(lab5_share, 'config', 'bridge.yaml'),
            'use_sim_time': True,
        }],
        output='screen')

    drive_test = Node(
        package='lab5',
        executable='drive_test',
        output='screen',
        on_exit=Shutdown(reason='drive_test finished'),
        condition=IfCondition(test_drive))

    return LaunchDescription([
        *declare_args,
        resource_path,
        gz_server,
        gz_gui,
        spawn_robot,
        robot_state_publisher,
        bridge,
        drive_test,
    ])
