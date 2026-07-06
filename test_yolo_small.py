"""
模拟 ESP32 效果 — 192x192 分辨率下人检测测试
按 Q 退出
"""
import cv2
from ultralytics import YOLO

model = YOLO("yolov8n.pt")
print("✅ YOLOv8n 加载成功")

cap = cv2.VideoCapture(0)
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)

print("🎥 测试 192x192 分辨率下人检测效果")
print("按 Q 退出\n")

while True:
    ret, frame = cap.read()
    if not ret:
        break

    # 模拟 ESP32 分辨率: 压缩到 192x192 再检测
    img_small = cv2.resize(frame, (192, 192))
    results = model(img_small, verbose=False)

    # 把检测结果映射回原图（放大显示）
    annotated = frame.copy()
    boxes = results[0].boxes

    # 缩放比例
    scale_x = frame.shape[1] / 192
    scale_y = frame.shape[0] / 192

    persons = [b for b in boxes if int(b.cls[0]) == 0]

    for box in boxes:
        x1, y1, x2, y2 = box.xyxy[0].tolist()
        conf = float(box.conf[0])
        cls_name = model.names[int(box.cls[0])]
        # 映射回原图尺寸
        x1, x2 = int(x1 * scale_x), int(x2 * scale_x)
        y1, y2 = int(y1 * scale_y), int(y2 * scale_y)
        cv2.rectangle(annotated, (x1, y1), (x2, y2), (0, 255, 0), 2)
        cv2.putText(annotated, f"{cls_name} {conf:.2f}", (x1, y1-5),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 0), 2)

    # 右上角显示信息
    infer_ms = results[0].speed.get('inference', 0)
    cv2.putText(annotated, f"Input: 192x192 | YOLO: {infer_ms:.1f}ms",
                (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 255, 0), 2)
    cv2.putText(annotated, f"Person: {len(persons)}",
                (10, 55), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 255, 255), 2)

    # 左上角放小图预览
    small_preview = cv2.resize(img_small, (96, 96))
    annotated[10:106, 10:106] = small_preview
    cv2.rectangle(annotated, (10, 10), (106, 106), (0, 255, 0), 1)
    cv2.putText(annotated, "192x192", (10, 104),
                cv2.FONT_HERSHEY_SIMPLEX, 0.3, (0, 255, 0), 1)

    cv2.imshow("ESP32 Simulator - 192x192 YOLO Detection", annotated)

    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()
