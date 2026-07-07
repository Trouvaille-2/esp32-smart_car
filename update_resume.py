"""更新简历 - 添加ESP32智能小车项目"""
import docx
from docx.oxml.ns import qn
from docx.oxml import OxmlElement

doc = docx.Document('孟凡华.docx')
paragraphs = doc.paragraphs

# 定位关键位置
target_idx = honor_idx = last_project_para_idx = None
for i, p in enumerate(paragraphs):
    if '基于STM32的裸机多功能智能手表系统' in p.text:
        target_idx = i
    if '荣誉奖项' in p.text:
        honor_idx = i
    if '项目链接' in p.text:
        last_project_para_idx = i

print(f'project_start: {target_idx}')
print(f'honor_start: {honor_idx}')
print(f'last_project_link: {last_project_para_idx}')

# ===== 新增项目 =====
new_project = [
    '基于ESP32-S3的智能视觉小车系统',
    '项目背景：为拓展嵌入式AI开发能力，掌握ESP32-S3平台与计算机视觉技术，独立设计并实现一款基于YOLOv8n-CBAM目标检测的智能视觉小车，覆盖硬件电路、WiFi图传、深度学习部署、电机控制全流程。',
    '项目职责：基于ESP-IDF框架完成ESP32-S3外设驱动开发，包括LEDC双通道PWM电机调速、TB6612FNG电机驱动、OV2640摄像头驱动；自主实现MJPEG流WiFi图传HTTP服务器与目标跟随控制算法；完成YOLOv8n模型量化(INT8)并在ESP32-S3端侧部署。项目采用模块化组件设计，涵盖CAMERA/MOTOR/PWM/WIFI_STREAM等独立组件。',
    '项目成果：成功实现小车四向运动控制、OV2640 200万像素摄像头实时图传、浏览器端拍照与分辨率切换；通过192x192小分辨率YOLOv8n目标检测验证(人+乒乓球)，具备端侧视觉跟随能力；完整覆盖嵌入式AI从硬件搭建、驱动开发到模型部署的全栈流程。',
    '项目链接：https://github.com/Trouvaille-2/esp32-smart_car',
]

def make_paragraph(text, font_size=21):
    """创建一个带样式的段落元素"""
    p = OxmlElement('w:p')
    r = OxmlElement('w:r')
    p.append(r)
    t = OxmlElement('w:t')
    t.text = text
    r.append(t)
    rPr = OxmlElement('w:rPr')
    rFonts = OxmlElement('w:rFonts')
    rFonts.set(qn('w:eastAsia'), '宋体')
    rPr.append(rFonts)
    sz = OxmlElement('w:sz')
    sz.set(qn('w:val'), str(font_size))
    rPr.append(sz)
    r.insert(0, rPr)
    return p

# 在项目链接段落后插入新项目
p_link = paragraphs[last_project_para_idx]._element
parent = p_link.getparent()

# 先插入一个空行
parent.insert(parent.index(p_link) + 1, OxmlElement('w:p'))

# 再插入新项目内容
insert_pos = parent.index(p_link) + 2
for text in new_project:
    parent.insert(insert_pos, make_paragraph(text))
    insert_pos += 1

print('new project added')

# ===== 更新技能 =====
skill_start = None
self_eval_idx = None
for i, p in enumerate(paragraphs):
    if '相关技能' in p.text:
        skill_start = i
    if '自我评价' in p.text:
        self_eval_idx = i

print(f'skill_start: {skill_start}, self_eval: {self_eval_idx}')

new_skills = [
    '平台扩展：具备ESP32-S3平台开发经验，熟悉ESP-IDF框架与FreeRTOS，掌握LEDC、WiFi AP/STA、HTTP Server等外设与协议栈开发。',
    '计算机视觉：了解YOLOv8n目标检测模型原理，具备模型量化(INT8)、ONNX导出与端侧部署经验。可用OpenCV进行图像采集与颜色阈值检测。',
]

# 找到技能部分最后一个非空段落
last_skill_idx = None
for i in range(skill_start + 1, self_eval_idx):
    if paragraphs[i].text.strip():
        last_skill_idx = i

print(f'last_skill: {last_skill_idx}')

p_last_skill = paragraphs[last_skill_idx]._element
parent = p_last_skill.getparent()
insert_pos = parent.index(p_last_skill) + 1

for text in new_skills:
    parent.insert(insert_pos, make_paragraph(text))
    insert_pos += 1

print('skills updated')

# 保存
doc.save('孟凡华.docx')
print('DONE - 简历已更新')
