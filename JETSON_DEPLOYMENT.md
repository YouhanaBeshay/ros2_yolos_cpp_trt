# Jetson Orin NX Deployment — ros2_yolos_cpp_trt

Target: Jetson Orin NX 8GB (JetPack 6, CUDA 12.6, TensorRT 10.3.0, cuDNN 9.3, sm_87, 1 DLA core).
All steps below run **on the Jetson**, not the x86 dev machine.

## 1. Prerequisites (already present on JetPack 6)

- CUDA 12.6 toolkit (`/usr/local/cuda`)
- TensorRT 10.3 dev (`libnvinfer-dev`) — headers at `/usr/include/aarch64-linux-gnu`
- `trtexec` at `/usr/src/tensorrt/bin/trtexec`
- ROS 2 workspace with this package checked out (rename done: `ros2_yolos_cpp_trt`)

## 2. Convert ONNX models → TensorRT engines (on the Jetson)

Engines are arch + TRT-version locked. **Never copy engines built on an x86 machine.**
DLA engines must be built with fixed input shapes (640x640 below).

```bash
TRTEXEC=/usr/src/tensorrt/bin/trtexec

# DLA variant (robot default) — fixed 640 input, FP16, GPU fallback for unsupported ops
$TRTEXEC --onnx=yolo11n.onnx --saveEngine=yolo11n_dla.engine \
         --fp16 --useDLACore=0 --allowGPUFallback

# GPU variant (max FPS / fallback-heavy models)
$TRTEXEC --onnx=yolo11n.onnx --saveEngine=yolo11n_gpu.engine --fp16
```

Repeat per task model (detector/segmentor/pose/obb/classifier).

## 3. Build the workspace (on the Jetson)

```bash
source /opt/ros/$ROS_DISTRO/setup.bash
colcon build --packages-select ros2_yolos_cpp_trt \
  --cmake-args -DCMAKE_CUDA_ARCHITECTURES=87
```

## 4. Run a node

```bash
# DLA (default)
ros2 launch ros2_yolos_cpp_trt detector.launch.py \
  model_path:=/models/yolo11n_dla.engine \
  labels_path:=/models/coco.names \
  dla_core:=0

# GPU
ros2 launch ros2_yolos_cpp_trt detector.launch.py \
  model_path:=/models/yolo11n_gpu.engine \
  labels_path:=/models/coco.names \
  dla_core:=-1
```

`dla_core` **must match** the engine variant: `0` = DLA-built engine, `-1` = GPU-built engine.
Mismatch fails at node load with a runtime error (expected).

## 5. Verification & profiling

1. `sudo jetson_clocks` for stable clocks
2. Compare FPS vs the ONNX baseline per task; watch `publish_timing` topic
3. Check engine fallback health:
   `$TRTEXEC --loadEngine=<task>_dla.engine --verbose` or inspect node logs for `[WARN] DLA`
4. If a task's DLA engine is slower than GPU (fallback-heavy layers cause DLA↔GPU sync),
   switch that task to the GPU engine (`dla_core: -1`)

## 6. Notes

- CUDA graph capture is disabled on dynamic-shape/DLA paths automatically
  (the vendored fork falls back to `enqueueV3`, trt_session_base.hpp)
- 8GB RAM: prefer FP16 engines; check `jetson_release`/`free -h` when multiple nodes run
- The ONNX Runtime path is gone: adapters construct TRT sessions with `dla_core`
  (`-1` = GPU), config `YolosConfig::dla_core` (default `0` = DLA)
