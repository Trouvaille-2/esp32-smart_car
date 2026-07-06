"""生成项目书"""
import docx
from docx.shared import Inches, Pt, Cm, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.enum.table import WD_TABLE_ALIGNMENT
from docx.oxml.ns import qn
import datetime, os

doc = docx.Document()

# 样式
style = doc.styles['Normal']
font = style.font
font.name = '宋体'
font.size = Pt(12)
style.element.rPr.rFonts.set(qn('w:eastAsia'), '宋体')

# ===== 封面 =====
for _ in range(4):
    doc.add_paragraph()

p = doc.add_paragraph()
p.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = p.add_run('ESP32-S3 智能视觉小车\n项目设计报告')
run.font.size = Pt(26)
run.font.bold = True
run.font.color.rgb = RGBColor(0x1A, 0x56, 0xDB)

doc.add_paragraph()
p = doc.add_paragraph()
p.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = p.add_run('基于 YOLOv8n-CBAM 的实时目标检测与跟随系统')
run.font.size = Pt(14)
run.font.color.rgb = RGBColor(0x55, 0x55, 0x55)

doc.add_paragraph()
doc.add_paragraph()

info = [
    ('项目平台', 'ESP32-S3 + ESP-IDF 5.4'),
    ('检测模型', 'YOLOv8n + CBAM 注意力机制'),
    ('摄像头', 'OV2640 (200万像素)'),
    ('电机驱动', 'TB6612FNG'),
    ('完成日期', datetime.date.today().strftime('%Y年%m月%d日')),
]
for label, value in info:
    p = doc.add_paragraph()
    p.alignment = WD_ALIGN_PARAGRAPH.CENTER
    run = p.add_run(f'{label}：{value}')
    run.font.size = Pt(13)

doc.add_page_break()

# ===== 辅助函数 =====
def add_h(text, level=1):
    h = doc.add_heading(text, level=level)
    for r in h.runs:
        r.font.color.rgb = RGBColor(0x1A, 0x56, 0xDB)
    return h

def add_p(text):
    p = doc.add_paragraph()
    p.paragraph_format.first_line_indent = Cm(0.74)
    p.paragraph_format.line_spacing = 1.5
    r = p.add_run(text)
    r.font.size = Pt(12)

def add_b(text):
    p = doc.add_paragraph(style='List Bullet')
    p.add_run(text).font.size = Pt(11)

def add_c(text):
    p = doc.add_paragraph()
    r = p.add_run(text)
    r.font.name = 'Consolas'
    r.font.size = Pt(9)

# ===== 1 项目概述 =====
add_h('1  项目概述', 1)
add_h('1.1  项目背景', 2)
add_p('随着边缘计算和嵌入式AI技术的快速发展，在资源受限的微控制器上部署深度学习模型已成为可能。ESP32-S3 作为乐鑫推出的 AIoT 芯片，搭载 Xtensa LX7 双核处理器和高达 8MB 的 PSRAM，为在端侧运行轻量级神经网络提供了硬件基础。')
add_p('本项目设计并实现了一款基于 ESP32-S3 的智能视觉小车，通过摄像头实时采集图像，利用改进的 YOLOv8n-CBAM 目标检测模型识别目标（人和乒乓球），并控制小车底盘进行自主跟随运动。')

add_h('1.2  功能目标', 2)
add_p('本项目的核心功能目标如下：')
for g in [
    '实时目标检测：在 ESP32-S3 上以 192x192 分辨率运行改进的 YOLOv8n 模型',
    'WiFi 图传：将摄像头画面通过 MJPEG 流实时传输到浏览器',
    '自主跟随：根据目标位置控制小车转向和速度',
    '轻量部署：通过 INT8 量化将模型压缩至 3MB 以内',
]:
    add_b(g)

# ===== 2 系统总体设计 =====
add_h('2  系统总体设计', 1)
add_h('2.1  系统架构', 2)
add_p('系统采用分层架构，从上到下依次为应用层、组件层和硬件层。')
add_c(
    '应用层：main.c — 系统初始化、任务调度\n'
    '组件层：CAMERA / WIFI_STREAM / MOTOR / PWM / LED\n'
    '硬件层：ESP32-S3 + OV2640 + TB6612FNG + 直流电机'
)

add_h('2.2  硬件方案', 2)
table = doc.add_table(rows=5, cols=3)
table.style = 'Light Shading Accent 1'
for i, row in enumerate([
    ('模块', '型号', '功能'),
    ('主控', 'ESP32-S3 N16R8', '16MB Flash + 8MB PSRAM'),
    ('摄像头', 'OV2640', '200万像素，JPEG输出'),
    ('电机驱动', 'TB6612FNG', '双通道 H 桥，1.2A'),
    ('电源', '2x18650 + 降压模块', '7.4V -> 5V/3.3V'),
]):
    for j, v in enumerate(row):
        table.cell(i, j).text = v

# ===== 3 硬件设计 =====
add_h('3  硬件设计', 1)
add_h('3.1  主控选型', 2)
add_p('选用 ESP32-S3-CAM N16R8，搭载 Xtensa LX7 双核处理器，主频 240MHz，集成 16MB Flash 和 8MB PSRAM。板载 OV2640 摄像头 FPC 接口，即插即用。')

add_h('3.2  电机驱动', 2)
add_p('TB6612FNG 双通道 H 桥驱动器，每通道 1.2A。四路电机左右分组并联。ESP32 GPIO1/21 输出 PWM 调速，GPIO2/3/39/40 控制方向。')

add_h('3.3  摄像头', 2)
add_p('OV2640 配置为 QVGA(320x240)、JPEG 输出，双缓冲模式，图像存放在 PSRAM 中。与 ESP32-S3-CAM 通过 FPC 排线连接。')

add_h('3.4  电源方案', 2)
add_p('2x18650 串联(7.4V) -> 多路降压模块 -> 5V(ESP32) + 3.3V(TB6612 VCC/STBY)。电机直接从电池取电。所有 GND 共地。')

add_h('3.5  引脚分配', 2)
add_c(
    'GPIO1  -> PWMA    左轮PWM\n'
    'GPIO2  -> AIN1    左轮方向\n'
    'GPIO3  -> AIN2    左轮方向\n'
    'GPIO21 -> PWMB    右轮PWM\n'
    'GPIO39 -> BIN1    右轮方向\n'
    'GPIO40 -> BIN2    右轮方向\n'
    'GPIO14 -> LED     指示灯\n'
    '摄像头占用: GPIO4-13,15-18 (FPC排线)'
)

# ===== 4 软件设计 =====
add_h('4  软件设计', 1)
add_h('4.1  PWM 电机调速', 2)
add_p('基于 LEDC 外设，10位分辨率(0~1023)，1kHz 频率。左右轮各一个通道共享定时器。')

add_h('4.2  TB6612FNG 驱动', 2)
add_p('封装全部电机控制逻辑，提供 motor_forward/motor_backward/motor_turn_left/motor_turn_right/motor_set_speed 等 API。motor_set_speed 支持左右轮独立正反转控制，是视觉跟随的核心接口。')

add_h('4.3  OV2640 摄像头', 2)
add_p('使用 esp32-camera 官方库，配置为两帧缓冲 JPEG 输出。提供 camera_init/camera_capture/camera_return_frame 三个核心 API。')

add_h('4.4  WiFi 图传', 2)
add_p('ESP32 作为AP (SSID: ESP32-Car)，启动 HTTP 服务器通过 MJPEG 流传输画面。浏览器访问 192.168.4.1 即可查看实时画面，方便调试。')

add_h('4.5  主程序流程', 2)
add_c(
    'app_main():\n'
    '  1. led_init()      指示灯初始化\n'
    '  2. motor_init()    电机驱动初始化\n'
    '  3. camera_init()   OV2640 初始化\n'
    '  4. wifi_stream_start()  AP+图传启动\n'
    '  5. while(1): 电机测试序列 (前进->后退->左转->右转->停止)'
)

# ===== 5 目标检测模型 =====
add_h('5  目标检测模型', 1)
add_h('5.1  YOLOv8n 基础模型', 2)
add_p('YOLOv8n 是最轻量的 YOLOv8 版本，约 315 万参数，模型大小 6.2MB(FP32)。包含 CSPDarknet 骨干网络、PAN-FPN 特征金字塔和解耦检测头。')

add_h('5.2  CBAM 改进', 2)
add_p('在骨干网络末端引入 CBAM (Convolutional Block Attention Module)，由通道注意力和空间注意力串联组成，提升小目标检测能力。参数量仅增加约 0.5%，预期检测精度提升 2-3 个百分点。')

add_h('5.3  量化部署', 2)
add_p('量化流程：FP32 -> ONNX (192x192) -> INT8 量化 -> ESP32-S3 部署。量化后模型约 1.5~3MB，利用 PSRAM 运行。')
add_b('使用 COCO 预训练权重作为初始参数')
add_b('192x192 分辨率保证帧率')
add_b('INT8 量化降低模型体积和推理耗时')

add_h('5.4  小分辨率验证', 2)
add_p('在 PC 端使用 RTX 4060 GPU 测试 192x192 分辨率下人检测效果。结果表明：在 192x192 的低分辨率下，YOLOv8n 仍能稳定检测到行人，置信度 0.7 以上。该验证证明了将模型部署到 ESP32-S3 的技术可行性。')

# ===== 6 目标跟随策略 =====
add_h('6  目标跟随策略', 1)
add_h('6.1  转向控制', 2)
add_p('根据目标检测框中心 x 坐标与画面中心的偏差控制转向：设定 20px 死区避免抖动，偏差超出死区时差速转向。')
add_c(
    'dx = target_cx - frame_center_x\n'
    'if abs(dx) < 20:  保持直行\n'
    'elif dx < -20:    左转 (左轮减速/右轮加速)\n'
    'elif dx > 20:     右转 (右轮减速/左轮加速)'
)

add_h('6.2  速度控制', 2)
add_p('根据检测框面积估算目标距离：面积小(远) -> 全速，面积适中 -> 匀速，面积大(太近) -> 减速/后退。')

# ===== 7 项目进度 =====
add_h('7  项目进度', 1)
table2 = doc.add_table(rows=5, cols=3)
table2.style = 'Light Shading Accent 1'
for i, row in enumerate([
    ('阶段', '任务', '状态'),
    ('第一阶段', '底盘驱动(电机+PWM)', '已完成'),
    ('第二阶段', '摄像头驱动+WiFi图传', '代码已完成，待调试'),
    ('第三阶段', '模型训练+改进+部署', '环境已搭建'),
    ('第四阶段', '视觉运动融合(目标跟随)', '待开发'),
]):
    for j, v in enumerate(row):
        table2.cell(i, j).text = v

# ===== 8 总结 =====
add_h('8  总结与展望', 1)
add_p('本项目设计了一款基于 ESP32-S3 的智能视觉小车，涵盖嵌入式硬件、驱动开发、WiFi 图传、深度学习模型改进与部署。采用 YOLOv8n-CBAM 作为检测模型，在 192x192 分辨率下实现人和乒乓球检测，并通过差速控制实现目标跟随。')
add_p('目前已完成底盘驱动和摄像头驱动的软件开发，PC 端 YOLO 环境已就绪。后续将完成模型训练与 ESP32-S3 部署调试，实现完整的视觉跟随功能。')

# 保存
out_path = os.path.join(os.path.dirname(__file__), '项目书.docx')
doc.save(out_path)
print(f'项目书已生成: {out_path}')
