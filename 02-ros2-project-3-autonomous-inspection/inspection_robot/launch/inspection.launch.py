import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():

    config = os.path.join(
        get_package_share_directory('inspection_robot'),
        'config',
        'mission_params.yaml'
    )

    return LaunchDescription([
        Node(
            package='inspection_robot',
            executable='mission_manager',
            name='mission_manager',
            parameters=[config],
            output='screen'
        )
    ])
