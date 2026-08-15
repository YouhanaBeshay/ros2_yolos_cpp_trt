// Copyright 2024 YOLOs-CPP Team
// SPDX-License-Identifier: AGPL-3.0

#ifndef ROS2_YOLOS_CPP_TRT__NODES__DETECTOR_NODE_HPP_
#define ROS2_YOLOS_CPP_TRT__NODES__DETECTOR_NODE_HPP_

#include <memory>
#include <string>

#include <rclcpp/rclcpp.hpp>
#include <rclcpp_lifecycle/lifecycle_node.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <vision_msgs/msg/detection2_d_array.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>

#include "ros2_yolos_cpp_trt/visibility_control.hpp"
#include "ros2_yolos_cpp_trt/adapters/detector_adapter.hpp"

namespace ros2_yolos_cpp_trt {

class ROS2_YOLOS_CPP_TRT_PUBLIC YolosDetectorNode : public rclcpp_lifecycle::LifecycleNode {
public:
  explicit YolosDetectorNode(const rclcpp::NodeOptions& options);
  ~YolosDetectorNode() override = default;

  using CallbackReturn = rclcpp_lifecycle::node_interfaces::LifecycleNodeInterface::CallbackReturn;
  
  CallbackReturn on_configure(const rclcpp_lifecycle::State& state) override;
  CallbackReturn on_activate(const rclcpp_lifecycle::State& state) override;
  CallbackReturn on_deactivate(const rclcpp_lifecycle::State& state) override;
  CallbackReturn on_cleanup(const rclcpp_lifecycle::State& state) override;
  CallbackReturn on_shutdown(const rclcpp_lifecycle::State& state) override;

private:
  void imageCallback(const sensor_msgs::msg::Image::ConstSharedPtr& img_msg);
  void declareParameters();
  YolosConfig loadConfig();
  bool shouldProcess(const rclcpp::Time& stamp);

  std::unique_ptr<IDetectorAdapter> detector_;
  rclcpp::CallbackGroup::SharedPtr inference_cb_group_;
  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;

  rclcpp_lifecycle::LifecyclePublisher<vision_msgs::msg::Detection2DArray>::SharedPtr det_pub_;
  rclcpp_lifecycle::LifecyclePublisher<sensor_msgs::msg::Image>::SharedPtr debug_pub_;
  rclcpp_lifecycle::LifecyclePublisher<std_msgs::msg::Float64MultiArray>::SharedPtr timing_pub_;

  std::string model_path_, labels_path_, yolo_version_;
  int dla_core_{0};
  bool publish_debug_image_, publish_timing_;
  float conf_threshold_, nms_threshold_;

  // Inference rate limiting. 0 = process every frame (default, previous behaviour).
  // Deadline-based rather than a delta from the last accepted frame: a delta test
  // quantises the output to source_rate/N (a 5 Hz source could only give 5/2.5/1.67 Hz),
  // whereas advancing a deadline holds the requested average with at most one source
  // period of jitter.
  double max_inference_rate_{0.0};
  rclcpp::Time next_inference_deadline_{0, 0, RCL_ROS_TIME};
  bool has_inference_deadline_{false};
};

}  // namespace ros2_yolos_cpp_trt

#endif  // ROS2_YOLOS_CPP_TRT__NODES__DETECTOR_NODE_HPP_
