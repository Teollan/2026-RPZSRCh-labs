import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def spawner(*arguments):
    return Node(
        package='controller_manager',
        executable='spawner',
        arguments=[*arguments, '--controller-manager', '/controller_manager'],
    )


def generate_launch_description():
    share = get_package_share_directory('lab3_servo_controller')

    with open(os.path.join(share, 'description', 'servo.urdf')) as urdf:
        robot_description = urdf.read()

    return LaunchDescription([
        Node(
            package='robot_state_publisher',
            executable='robot_state_publisher',
            parameters=[{'robot_description': robot_description}],
        ),
        Node(
            package='controller_manager',
            executable='ros2_control_node',
            parameters=[os.path.join(share, 'config', 'controllers.yaml')],
            remappings=[('~/robot_description', '/robot_description')],
            output='screen',
        ),
        spawner('joint_state_broadcaster'),
        spawner('p_controller'),
        spawner('pd_controller', '--inactive'),
        Node(
            package='lab3_servo_controller',
            executable='robot_brain',
            output='screen',
        ),
    ])
