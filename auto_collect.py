"""
自动数据集采集工具
用法：
  1. ESP32 通电，连 WiFi "ESP32-Car"
  2. 打开 http://192.168.4.1 确认画面正常
  3. 运行本脚本
  4. 人/球站在摄像头前，小车会自动移动，脚本自动每秒拍照
  5. 按 Ctrl+C 停止

  照片保存在 dataset/auto/ 目录下，按时间戳命名
"""
import os
import time
import urllib.request
import sys
from datetime import datetime

ESP32_IP = input(f'ESP32 IP (默认 192.168.4.1): ').strip() or '192.168.4.1'
capture_url = f'http://{ESP32_IP}/capture'
save_dir = 'dataset/auto'

os.makedirs(save_dir, exist_ok=True)

print(f'\n📷 连接 ESP32 图传: {capture_url}')
print(f'📁 照片保存到: {save_dir}/')
print(f'⏱  每秒自动拍照，按 Ctrl+C 停止\n')

# 先测试连接
try:
    urllib.request.urlopen(f'http://{ESP32_IP}/status', timeout=5)
    print('✅ ESP32 连接成功！')
except:
    print('❌ 无法连接 ESP32，请检查 WiFi 和 IP')
    sys.exit(1)

print('\n===== 开始采集 =====')
print('把摄像头对准人或球，小车会自动移动')
print('照片会自动保存，结束后手动分类到 person/ 和 pingpong_ball/\n')

count = 0
try:
    while True:
        # 生成文件名：采集时间
        ts = datetime.now().strftime('%Y%m%d_%H%M%S_%f')[:-3]
        filename = f'{save_dir}/capture_{ts}.jpg'

        # 从 ESP32 下载照片
        try:
            resp = urllib.request.urlopen(capture_url, timeout=3)
            img_data = resp.read()
            with open(filename, 'wb') as f:
                f.write(img_data)
            count += 1
            print(f'[{count:3d}] ✅ {filename}  ({len(img_data)//1024}KB)')
        except Exception as e:
            print(f'[{count:3d}] ❌ 拍照失败: {e}')

        # 等待 1 秒
        time.sleep(1)

except KeyboardInterrupt:
    print(f'\n\n===== 采集结束 =====')
    print(f'共采集 {count} 张照片')
    print(f'文件位置: {os.path.abspath(save_dir)}/')
    print(f'\n下一步：把这些照片分类到 dataset/raw/person/ 和 dataset/raw/pingpong_ball/')
    print(f'然后安装 LabelImg 进行标注')
