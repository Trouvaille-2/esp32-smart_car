#ifndef __CAMERA_H__
#define __CAMERA_H__

#include <stdint.h>
#include <stddef.h>   /* size_t */

/**
 * @brief 初始化 OV2640 摄像头 (ESP32-S3-CAM N16R8)
 *        分辨率: QVGA (320x240), 格式: JPEG
 * @return 0=成功, -1=失败
 */
int camera_init(void);

/**
 * @brief 获取一帧 JPEG 图像
 * @param out_len  输出: 图像数据长度
 * @return 图像数据指针 (调用者无需释放，但下一次 capture 会覆盖)
 */
uint8_t *camera_capture(size_t *out_len);

/**
 * @brief 释放帧缓冲区 (capture 后不再需要时必须调用)
 */
void camera_return_frame(void);

/**
 * @brief 反初始化摄像头
 */
void camera_deinit(void);

#endif
