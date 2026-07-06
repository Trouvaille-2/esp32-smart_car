"""
YOLOv8n 实时检测 — 测试跟人效果
按 Q 退出
"""
import cv2
from ultralytics import YOLO

# 加载模型
model = YOLO("yolov8n.pt")
print("✅ YOLOv8n 加载成功")

# 打开摄像头 (0 = 默认摄像头)
cap = cv2.VideoCapture(0)
if not cap.isOpened():
    print("❌ 无法打开摄像头")
    exit()

# 设置较低分辨率，模拟 ESP32 效果
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)

print("🎥 摄像头已打开，开始检测...")
print("按 Q 退出")

while True:
    ret, frame = cap.read()
    if not ret:
        break

    # YOLO 检测
    results = model(frame, verbose=False)

    # 绘制检测结果
    annotated = results[0].plot()

    # 显示 FPS
    fps = results[0].speed
    cv2.putText(annotated, f"YOLO: {fps.get('inference',0):.1f}ms",
                (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 0), 2)

    # 统计检测到的 person 数量
    boxes = results[0].boxes
    persons = [b for b in boxes if int(b.cls[0]) == 0]  # class 0 = person
    if persons:
        cv2.putText(annotated, f"Person: {len(persons)}",
                    (10, 60), cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 255), 2)
        # 显示第一个人的中心点坐标
        p = persons[0]
        x1, y1, x2, y2 = p.xyxy[0].tolist()
        cx = int((x1 + x2) / 2)
        cv2.circle(annotated, (cx, int((y1+y2)/2)), 5, (0, 0, 255), -1)
        cv2.putText(annotated, f"Center: ({cx})",
                    (10, 90), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (255, 0, 0), 2)

    cv2.imshow("YOLOv8n - Person Detection", annotated)

    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()
