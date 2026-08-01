# Copyright 2024 YOLOs-CPP Team
# SPDX-License-Identifier: AGPL-3.0

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import ComposableNodeContainer
from launch_ros.descriptions import ComposableNode


def generate_launch_description():
    """Launch YOLO pose node as composable lifecycle node."""
    
    model_path_arg = DeclareLaunchArgument(
        'model_path',
        description='Path to TensorRT engine file (.engine / .trt)'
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

    container = ComposableNodeContainer(
        name='yolos_pose_container',
        namespace='',
        package='rclcpp_components',
        executable='component_container_mt',
        composable_node_descriptions=[
            ComposableNode(
                package='ros2_yolos_cpp_trt',
                plugin='ros2_yolos_cpp_trt::YolosPoseNode',
                name='yolos_pose',
                parameters=[{
                    'model_path': LaunchConfiguration('model_path'),
                    # Pose models typically don't strictly need external labels for basic drawing,
                    # but config struct might expect it. However, PoseNode loadConfig implementation
                    # usually just needs model_path.
                    'dla_core': LaunchConfiguration('dla_core'),
                    'conf_threshold': LaunchConfiguration('conf_threshold'),
                    'nms_threshold': 0.45,
                    'publish_debug_image': True,
                }],
                remappings=[
                    ('~/image_raw', LaunchConfiguration('image_topic')),
                ],
            ),
        ],
        output='screen',
    )

    return LaunchDescription([
        model_path_arg,
        dla_core_arg,
        conf_threshold_arg,
        image_topic_arg,
        container,
    ])
