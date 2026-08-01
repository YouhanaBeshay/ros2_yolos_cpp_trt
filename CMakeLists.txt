# =============================================================================
# ros2_yolos_cpp_trt - ROS 2 Wrapper for YOLOs-CPP-TensorRT Inference Library
# =============================================================================
# Production-grade YOLO inference nodes with lifecycle management,
# zero-copy composition, and adapter layer for loose coupling.
# Inference backend: TensorRT (CUDA / DLA) on Jetson.
# =============================================================================
cmake_minimum_required(VERSION 3.18)
project(ros2_yolos_cpp_trt VERSION 1.0.0 LANGUAGES C CXX CUDA)

# =============================================================================
# C++ Standard
# =============================================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to Release build if not specified
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# =============================================================================
# Build Options
# =============================================================================
option(BUILD_TESTING "Build tests" ON)

# =============================================================================
# Find ROS 2 Dependencies
# =============================================================================
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_lifecycle REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(image_transport REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(vision_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(lifecycle_msgs REQUIRED)
find_package(rosidl_default_generators REQUIRED)

# =============================================================================
# Find OpenCV
# =============================================================================
find_package(OpenCV REQUIRED)
message(STATUS "OpenCV version: ${OpenCV_VERSION}")

# =============================================================================
# Platform Detection — Jetson vs x86
# =============================================================================
set(IS_JETSON OFF)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64")
  if(EXISTS "/etc/nv_tegra_release" OR EXISTS "/usr/lib/aarch64-linux-gnu/tegra")
    set(IS_JETSON ON)
    message(STATUS "Platform: NVIDIA Jetson (aarch64)")
  else()
    message(STATUS "Platform: aarch64 (non-Jetson)")
  endif()
else()
  message(STATUS "Platform: ${CMAKE_SYSTEM_PROCESSOR}")
endif()

# =============================================================================
# CUDA
# =============================================================================
find_package(CUDAToolkit REQUIRED)
message(STATUS "CUDA Toolkit: ${CUDAToolkit_VERSION}")

# Set SM architectures
if(NOT DEFINED CMAKE_CUDA_ARCHITECTURES)
  if(IS_JETSON)
    set(CMAKE_CUDA_ARCHITECTURES "87")   # Jetson Orin (NX / Nano / AGX) = sm_87
  else()
    set(CMAKE_CUDA_ARCHITECTURES "86")   # x86 dev machine (RTX 30-series = sm_86)
  endif()
endif()
message(STATUS "CUDA architectures: ${CMAKE_CUDA_ARCHITECTURES}")

# =============================================================================
# TensorRT - Find System Installation
# =============================================================================
if(NOT DEFINED TENSORRT_DIR)
  set(TENSORRT_SEARCH_PATHS
    "/usr/lib/aarch64-linux-gnu"          # Jetson (JetPack)
    "/usr/lib/x86_64-linux-gnu"           # Ubuntu x86 system install
    "/usr/local/tensorrt"                 # Manual install
    "$ENV{TENSORRT_DIR}"                  # Environment variable
    "${CMAKE_SOURCE_DIR}/TensorRT"        # Local copy
  )
  foreach(path ${TENSORRT_SEARCH_PATHS})
    if(EXISTS "${path}/libnvinfer.so" OR EXISTS "${path}/lib/libnvinfer.so")
      set(TENSORRT_DIR "${path}")
      break()
    endif()
  endforeach()
endif()

find_path(TENSORRT_INCLUDE_DIR NvInfer.h
  HINTS ${TENSORRT_DIR}/include /usr/include/x86_64-linux-gnu /usr/include/aarch64-linux-gnu /usr/include
)

find_library(NVINFER_LIB nvinfer
  HINTS ${TENSORRT_DIR}/lib ${TENSORRT_DIR} /usr/lib/x86_64-linux-gnu /usr/lib/aarch64-linux-gnu
)

if(NOT NVINFER_LIB)
  message(FATAL_ERROR
    "TensorRT not found!\n"
    "Install TensorRT or set TENSORRT_DIR:\n"
    "  cmake .. -DTENSORRT_DIR=/path/to/tensorrt\n"
    "On Jetson, TensorRT is pre-installed via JetPack.\n"
    "On x86, download from: https://developer.nvidia.com/tensorrt"
  )
endif()

message(STATUS "TensorRT include: ${TENSORRT_INCLUDE_DIR}")
message(STATUS "TensorRT lib: ${NVINFER_LIB}")

# =============================================================================
# YOLOs-CPP-TensorRT (header-only + CUDA preprocessing)
# =============================================================================
# Same-author library (Geekgineer/YOLOs-CPP-TensorRT), integrated directly
# under include/yolos/. Header-only, plus a single CUDA preprocessing kernel
# compiled into an object library below.
# =============================================================================

# =============================================================================
# Custom Messages (OBB Detection)
# =============================================================================
rosidl_generate_interfaces(${PROJECT_NAME}
  "msg/OrientedBoundingBox2D.msg"
  "msg/OBBDetection2D.msg"
  "msg/OBBDetection2DArray.msg"
  "msg/KeyPoint2D.msg"
  "msg/KeyPoint2DArray.msg"
  DEPENDENCIES std_msgs geometry_msgs
)

# =============================================================================
# Include Directories
# =============================================================================
include_directories(
  include
  ${TENSORRT_INCLUDE_DIR}
)

# =============================================================================
# CUDA Preprocessing Library (letterbox/BGR2RGB/normalize kernel)
# =============================================================================
add_library(cuda_preprocessing STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include/yolos/core/cuda_preprocessing.cu
)
target_include_directories(cuda_preprocessing PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/include
  ${TENSORRT_INCLUDE_DIR}
)
target_link_libraries(cuda_preprocessing PRIVATE
  CUDA::cudart
)
set_target_properties(cuda_preprocessing PROPERTIES
  CUDA_SEPARABLE_COMPILATION ON
  POSITION_INDEPENDENT_CODE ON
)

# =============================================================================
# Component Library
# =============================================================================
add_library(${PROJECT_NAME}_components SHARED
  # Adapters
  src/adapters/detector_adapter.cpp
  src/adapters/segmentor_adapter.cpp
  src/adapters/pose_adapter.cpp
  src/adapters/obb_adapter.cpp
  src/adapters/classifier_adapter.cpp
  # Message Converters
  src/conversion/detection_converter.cpp
  src/conversion/segmentation_converter.cpp
  src/conversion/pose_converter.cpp
  src/conversion/obb_converter.cpp
  src/conversion/classification_converter.cpp
  # Nodes
  src/nodes/detector_node.cpp
  src/nodes/segmentor_node.cpp
  src/nodes/pose_node.cpp
  src/nodes/obb_node.cpp
  src/nodes/classifier_node.cpp
)

target_include_directories(${PROJECT_NAME}_components PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(${PROJECT_NAME}_components
  ${NVINFER_LIB}
  ${OpenCV_LIBS}
  CUDA::cudart
  cuda_preprocessing
)

ament_target_dependencies(${PROJECT_NAME}_components
  rclcpp
  rclcpp_lifecycle
  rclcpp_components
  image_transport
  cv_bridge
  sensor_msgs
  vision_msgs
  std_msgs
  geometry_msgs
  lifecycle_msgs
)

# Link custom messages to component library
rosidl_get_typesupport_target(cpp_typesupport_target ${PROJECT_NAME} "rosidl_typesupport_cpp")
target_link_libraries(${PROJECT_NAME}_components "${cpp_typesupport_target}")

# =============================================================================
# Register Components
# =============================================================================
rclcpp_components_register_node(${PROJECT_NAME}_components
  PLUGIN "ros2_yolos_cpp_trt::YolosDetectorNode"
  EXECUTABLE yolos_detector_node
)

rclcpp_components_register_node(${PROJECT_NAME}_components
  PLUGIN "ros2_yolos_cpp_trt::YolosSegmentorNode"
  EXECUTABLE yolos_segmentor_node
)

rclcpp_components_register_node(${PROJECT_NAME}_components
  PLUGIN "ros2_yolos_cpp_trt::YolosPoseNode"
  EXECUTABLE yolos_pose_node
)

rclcpp_components_register_node(${PROJECT_NAME}_components
  PLUGIN "ros2_yolos_cpp_trt::YolosOBBNode"
  EXECUTABLE yolos_obb_node
)

rclcpp_components_register_node(${PROJECT_NAME}_components
  PLUGIN "ros2_yolos_cpp_trt::YolosClassifierNode"
  EXECUTABLE yolos_classifier_node
)

# =============================================================================
# Set RPATH for TensorRT
# =============================================================================
if(UNIX AND NOT APPLE)
  get_filename_component(TENSORRT_LIB_DIR ${NVINFER_LIB} DIRECTORY)
  set_target_properties(${PROJECT_NAME}_components PROPERTIES
    BUILD_RPATH "${TENSORRT_LIB_DIR}"
    INSTALL_RPATH "${TENSORRT_LIB_DIR}"
  )
endif()

# =============================================================================
# Installation
# =============================================================================
install(TARGETS ${PROJECT_NAME}_components
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(DIRECTORY include/
  DESTINATION include
)

install(DIRECTORY launch/
  DESTINATION share/${PROJECT_NAME}/launch
)

install(DIRECTORY config/
  DESTINATION share/${PROJECT_NAME}/config
)

# =============================================================================
# Testing
# =============================================================================
if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
  
  find_package(ament_cmake_gtest REQUIRED)
  
  # Unit tests (always run)
  ament_add_gtest(test_detection_converter
    test/unit/test_detection_converter.cpp
  )
  target_link_libraries(test_detection_converter ${PROJECT_NAME}_components)
  ament_target_dependencies(test_detection_converter rclcpp vision_msgs)
  
  # Integration tests (require model files via environment variables)
  # Set YOLOS_TEST_MODEL, YOLOS_TEST_LABELS, YOLOS_TEST_IMAGE to run
  
  macro(add_integration_test target_name source_file)
    ament_add_gtest(${target_name} ${source_file})
    target_link_libraries(${target_name} 
      ${PROJECT_NAME}_components 
      ${OpenCV_LIBS}
    )
    ament_target_dependencies(${target_name} rclcpp rclcpp_lifecycle)
  endmacro()

  add_integration_test(test_integration_detection test/integration/test_detection.cpp)
  add_integration_test(test_integration_segmentation test/integration/test_segmentation.cpp)
  add_integration_test(test_integration_pose test/integration/test_pose.cpp)
  add_integration_test(test_integration_obb test/integration/test_obb.cpp)
  add_integration_test(test_integration_classification test/integration/test_classification.cpp)
endif()

# =============================================================================
# Export
# =============================================================================
ament_export_include_directories(include)
ament_export_libraries(${PROJECT_NAME}_components)
ament_export_dependencies(
  rclcpp
  rclcpp_lifecycle
  rclcpp_components
  image_transport
  cv_bridge
  sensor_msgs
  vision_msgs
)

ament_package()

# =============================================================================
# Summary
# =============================================================================
message(STATUS "")
message(STATUS "=== ros2_yolos_cpp_trt Configuration ===")
message(STATUS "  Version:           ${PROJECT_VERSION}")
message(STATUS "  Build Type:        ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Standard:      ${CMAKE_CXX_STANDARD}")
message(STATUS "  OpenCV:            ${OpenCV_VERSION}")
message(STATUS "  CUDA Toolkit:      ${CUDAToolkit_VERSION}")
message(STATUS "  CUDA Architectures: ${CMAKE_CUDA_ARCHITECTURES}")
message(STATUS "  TensorRT:          ${NVINFER_LIB}")
message(STATUS "  Jetson:            ${IS_JETSON}")
message(STATUS "  YOLOs-TRT:         ${CMAKE_CURRENT_SOURCE_DIR}/include/yolos")
message(STATUS "")
