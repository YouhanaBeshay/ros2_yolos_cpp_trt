// Copyright 2024 YOLOs-CPP Team
// SPDX-License-Identifier: AGPL-3.0

#ifndef ROS2_YOLOS_CPP_TRT__ADAPTERS__OBB_ADAPTER_HPP_
#define ROS2_YOLOS_CPP_TRT__ADAPTERS__OBB_ADAPTER_HPP_

#include <memory>
#include <vector>
#include "ros2_yolos_cpp_trt/adapters/yolos_adapter_base.hpp"

namespace ros2_yolos_cpp_trt {

class ROS2_YOLOS_CPP_TRT_PUBLIC OBBAdapter : public IOBBAdapter {
public:
  OBBAdapter();
  ~OBBAdapter() override;
  OBBAdapter(OBBAdapter&&) noexcept;
  OBBAdapter& operator=(OBBAdapter&&) noexcept;

  bool initialize(const YolosConfig& config) override;
  [[nodiscard]] bool isInitialized() const noexcept override;
  void shutdown() override;
  [[nodiscard]] const std::vector<std::string>& getClassNames() const override;

  std::vector<OBBResult> detect(
    const cv::Mat& image,
    float conf_threshold,
    float nms_threshold,
    int max_det) override;

  void drawDetections(
    cv::Mat& image,
    const std::vector<OBBResult>& detections) override;

private:
  class Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace ros2_yolos_cpp_trt

#endif  // ROS2_YOLOS_CPP_TRT__ADAPTERS__OBB_ADAPTER_HPP_
