# Copyright 2024 YOLOs-CPP Team
# SPDX-License-Identifier: AGPL-3.0

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import ComposableNodeContainer, LifecycleNode
from launch_ros.descriptions import ComposableNode


def generate_launch_description():
    """Launch YOLO detector node as composable lifecycle node."""
    
    # Declare launch arguments
    model_path_arg = DeclareLaunchArgument(
        'model_path',
        description='Path to TensorRT engine file (.engine / .trt)'
    )
    labels_path_arg = DeclareLaunchArgument(
        'labels_path',
        description='Path to class names file'
    )
    dla_core_arg = DeclareLaunchArgument(
        'dla_core',
        default_value='0',
        description='DLA core index (-1 = GPU, 0/1 = DLA on Jetson)'
    )
    conf_threshold_arg = DeclareLaunchArgument(
        'conf_threshold',
        default_value='0.4',
        description='Confidence threshold'
    )
    image_topic_arg = DeclareLaunchArgument(
        'image_topic',
        default_value='/camera/image_raw',
        description='Input image topic'
    )
    camera_info_topic_arg = DeclareLaunchArgument(
        'camera_info_topic',
        default_value='/camera/camera_info',
        description='Camera info topic'
    )

    # Composable node container (multi-threaded for async inference)
    container = ComposableNodeContainer(
        name='yolos_container',
        namespace='',
        package='rclcpp_components',
        executable='component_container_mt',
        composable_node_descriptions=[
            ComposableNode(
                package='ros2_yolos_cpp_trt',
                plugin='ros2_yolos_cpp_trt::YolosDetectorNode',
                name='yolos_detector',
                parameters=[{
                    'model_path': LaunchConfiguration('model_path'),
                    'labels_path': LaunchConfiguration('labels_path'),
                    'dla_core': LaunchConfiguration('dla_core'),
                    'conf_threshold': LaunchConfiguration('conf_threshold'),
                    'nms_threshold': 0.45,
                    'publish_debug_image': True,
                    'publish_timing': True,
                }],
                remappings=[
                    ('~/image_raw', LaunchConfiguration('image_topic')),
                    ('~/camera_info', LaunchConfiguration('camera_info_topic')),
                ],
            ),
        ],
        output='screen',
    )

    return LaunchDescription([
        model_path_arg,
        labels_path_arg,
        dla_core_arg,
        conf_threshold_arg,
        image_topic_arg,
        camera_info_topic_arg,
        container,
    ])
