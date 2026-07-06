"""
数据采集工具 — 拍人和乒乓球
使用说明：
  1. 运行脚本，摄像头窗口弹出
  2. 按 P 拍人（对着镜头摆pose）
  3. 按 B 拍乒乓球（把球放在镜头前）
  4. 按 Q 退出
  5. 照片保存在 dataset/raw/ 目录下
"""
import cv2
import os
from datetime import datetime

# 创建目录
base_dir = 'dataset/raw'
for cls in ['person', 'pingpong_ball']:
    os.makedirs(f'{base_dir}/{cls}', exist_ok=True)

# 计数器
counters = {'person': 0, 'pingpong_ball': 0}

# 打开摄像头
cap = cv2.VideoCapture(0)
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)

print('='*50)
print('数据采集工具')
print('='*50)
print('按 P → 拍人   |   按 B → 拍乒乓球')
print('按 Q → 退出')
print('当前目录: dataset/raw/')
print('='*50)

while True:
    ret, frame = cap.read()
    if not ret:
        break

    # 显示信息
    display = frame.copy()
    cv2.putText(display, f'Person: {counters["person"]} | Ball: {counters["pingpong_ball"]}',
                (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 255, 0), 2)
    cv2.putText(display, '[P]erson  [B]all  [Q]uit',
                (10, 60), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (255, 255, 255), 2)

    cv2.imshow('Data Collection', display)
    key = cv2.waitKey(1) & 0xFF

    if key == ord('p'):
        cls = 'person'
        counters[cls] += 1
        timestamp = datetime.now().strftime('%Y%m%d_%H%M%S_%f')
        filename = f'{base_dir}/{cls}/{cls}_{timestamp}.jpg'
        # 保存全尺寸原图
        cv2.imwrite(filename, frame, [cv2.IMWRITE_JPEG_QUALITY, 95])
        print(f'[{counters[cls]:3d}] 已保存: {filename}')

    elif key == ord('b'):
        cls = 'pingpong_ball'
        counters[cls] += 1
        timestamp = datetime.now().strftime('%Y%m%d_%H%M%S_%f')
        filename = f'{base_dir}/{cls}/{cls}_{timestamp}.jpg'
        cv2.imwrite(filename, frame, [cv2.IMWRITE_JPEG_QUALITY, 95])
        print(f'[{counters[cls]:3d}] 已保存: {filename}')

    elif key == ord('q'):
        break

cap.release()
cv2.destroyAllWindows()

print()
print('采集结束！统计：')
for cls, count in counters.items():
    print(f'  {cls}: {count} 张')
print(f'总计: {sum(counters.values())} 张')
print(f'文件位置: {os.path.abspath(base_dir)}/')
