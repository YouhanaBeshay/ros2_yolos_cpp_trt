# OBBDetection2DArray.msg
# Array of oriented bounding box detections

# Timestamp and frame
std_msgs/Header header

# Array of OBB detections
ros2_yolos_cpp_trt/OBBDetection2D[] detections
