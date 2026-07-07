# YOLO 模型文件

训练好的模型放在此目录，支持以下格式：

1. **TensorFlow Lite (INT8)** — `yolov8n_192_int8.tflite`
   - 输入: 192×192×3 (INT8)
   - 输出: 84×网格×网格 (FP32)
   - 模型大小: ~1.5MB

2. 模型就绪后，参考 `components/DETECTOR/detector.c` 中的 TODO 完成部署
