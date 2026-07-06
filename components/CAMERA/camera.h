#ifndef __CAMERA_H__
#define __CAMERA_H__

#include <stdint.h>
#include <stddef.h>
#include "esp_camera.h"

/**
 * @brief 初始化 OV2640 摄像头 (ESP32-S3-CAM N16R8)
 *        自动检测 PSRAM，有则 VGA/JPEG，无则 QQVGA 降级
 * @return 0=成功, -1=失败
 */
int camera_init(void);

/**
 * @brief 获取一帧 JPEG 图像
 * @param out_len 输出: 图像数据长度
 * @return 图像数据指针 (调用者无需释放)
 */
uint8_t *camera_capture(size_t *out_len);

/**
 * @brief 释放帧缓冲区
 */
void camera_return_frame(void);

/**
 * @brief 获取传感器指针（用于调整参数、切换分辨率等）
 */
sensor_t *camera_get_sensor(void);

/**
 * @brief 获取当前帧的宽度和高度
 */
void camera_get_frame_size(uint16_t *width, uint16_t *height);

#endif
