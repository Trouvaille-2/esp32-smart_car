"""
自动数据集采集工具 - ESP32-CAM 拍照采集
改用 urllib.request 替代 raw socket，正确解析 HTTP Content-Length
"""
import os, time, sys, urllib.request
from datetime import datetime

ESP32_IP = input(f'ESP32 IP (默认 192.168.4.1): ').strip() or '192.168.4.1'
save_dir = 'dataset/auto'
os.makedirs(save_dir, exist_ok=True)

capture_url = f'http://{ESP32_IP}/capture'

# ── 连接预检 ──────────────────────────────────────────────
print(f'\n检测 ESP32 连接 {capture_url} ...', end=' ')
try:
    resp = urllib.request.urlopen(capture_url, timeout=3)
    data = resp.read()
    resp.close()
    print(f'✅ {len(data)//1024}KB')
except Exception as e:
    print(f'❌ {e}')
    print('请确认：')
    print('  1. 电脑已连接 ESP32-Car WiFi')
    print('  2. 浏览器打开 http://192.168.4.1 能正常显示')
    sys.exit(1)

print('按 Ctrl+C 停止\n')

count = 0

try:
    while True:
        ts = datetime.now().strftime('%Y%m%d_%H%M%S_%f')[:-3]
        filename = f'{save_dir}/capture_{ts}.jpg'

        try:
            resp = urllib.request.urlopen(capture_url, timeout=5)
            jpg_data = resp.read()
            resp.close()

            if len(jpg_data) < 1000:
                print(f'[{count:3d}] ❌ 图片太小（{len(jpg_data)} 字节），跳过')
                time.sleep(1)
                continue

            with open(filename, 'wb') as f:
                f.write(jpg_data)
            count += 1
            print(f'[{count:3d}] ✅ {len(jpg_data)//1024}KB')

        except Exception as e:
            print(f'[{count:3d}] ❌ {type(e).__name__}: {e}')

        time.sleep(1)

except KeyboardInterrupt:
    print(f'\n✅ 结束！共 {count} 张')
    print(f'📁 保存: {os.path.abspath(save_dir)}/')
