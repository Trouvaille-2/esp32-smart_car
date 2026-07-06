"""
用 ESP32 摄像头采集数据
使用方法：
  1. ESP32 通电，连 WiFi "ESP32-Car"
  2. 浏览器打开 http://192.168.4.1  确认画面正常
  3. 运行本脚本，输入 ESP32 的 IP 地址
  4. 按 P 拍人 | 按 B 拍球 | 按 Q 退出
"""
import cv2
import urllib.request
import numpy as np
import os
from datetime import datetime

ESP32_IP = input('输入 ESP32 IP (默认 192.168.4.1): ').strip() or '192.168.4.1'
stream_url = f'http://{ESP32_IP}/stream'

base_dir = 'dataset/raw'
for cls in ['person', 'pingpong_ball']:
    os.makedirs(f'{base_dir}/{cls}', exist_ok=True)

counters = {'person': 0, 'pingpong_ball': 0}
stream = urllib.request.urlopen(stream_url)
bytes_data = b''

print(f'\n连接 ESP32 图传: {stream_url}')
print('按 P → 拍人   |   按 B → 拍乒乓球   |   按 Q → 退出\n')

while True:
    try:
        bytes_data += stream.read(4096)
        a = bytes_data.find(b'\xff\xd8')
        b = bytes_data.find(b'\xff\xd9')
        if a != -1 and b != -1:
            jpg = bytes_data[a:b+2]
            bytes_data = bytes_data[b+2:]
            frame = cv2.imdecode(np.frombuffer(jpg, dtype=np.uint8), cv2.IMREAD_COLOR)
            if frame is not None:
                display = frame.copy()
                cv2.putText(display, f'Person: {counters["person"]} | Ball: {counters["pingpong_ball"]}',
                            (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 255, 0), 2)
                cv2.putText(display, '[P]erson  [B]all  [Q]uit',
                            (10, 55), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 2)
                cv2.imshow('ESP32 Data Collection', display)

                key = cv2.waitKey(1) & 0xFF
                if key == ord('p'):
                    cls = 'person'
                    counters[cls] += 1
                    ts = datetime.now().strftime('%Y%m%d_%H%M%S_%f')
                    fname = f'{base_dir}/{cls}/{cls}_{ts}.jpg'
                    cv2.imwrite(fname, frame, [cv2.IMWRITE_JPEG_QUALITY, 95])
                    print(f'[{counters[cls]:3d}] {cls} 已保存')
                elif key == ord('b'):
                    cls = 'pingpong_ball'
                    counters[cls] += 1
                    ts = datetime.now().strftime('%Y%m%d_%H%M%S_%f')
                    fname = f'{base_dir}/{cls}/{cls}_{ts}.jpg'
                    cv2.imwrite(fname, frame, [cv2.IMWRITE_JPEG_QUALITY, 95])
                    print(f'[{counters[cls]:3d}] {cls} 已保存')
                elif key == ord('q'):
                    break
    except Exception as e:
        print(f'连接错误: {e}')
        break

cv2.destroyAllWindows()
print(f'\n采集结束！共 {sum(counters.values())} 张')
print(f'person: {counters["person"]} | pingpong_ball: {counters["pingpong_ball"]}')
