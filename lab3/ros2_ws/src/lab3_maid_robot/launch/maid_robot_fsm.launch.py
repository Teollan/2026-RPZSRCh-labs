"""
    ros2 launch lab3_maid_robot maid_robot_fsm.launch.py
"""
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription([
        Node(
            package='lab3_maid_robot',
            executable='robot_brain_fsm',
            name='robot_brain_fsm',
            output='screen',
        ),
    ])
