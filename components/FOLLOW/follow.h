#ifndef __FOLLOW_H__
#define __FOLLOW_H__

#include <stdint.h>
#include <stddef.h>

/**
 * @brief 检测结果结构体
 */
typedef struct {
    int cx;        // 目标中心 x (0~319)
    int cy;        // 目标中心 y (0~239)
    int area;      // 检测框面积 (w*h)
    int detected;  // 1=检测到目标, 0=丢失
} det_result_t;

/**
 * @brief 初始化跟随控制
 */
void follow_init(void);

/**
 * @brief 根据检测结果控制小车
 * @param det  检测结果
 * @param frame_w  画面宽度 (通常 320)
 * @param frame_h  画面高度 (通常 240)
 */
void follow_update(det_result_t *det, int frame_w, int frame_h);

/**
 * @brief HSV 颜色检测乒乓球
 * @param frame    摄像头 JPEG 帧
 * @param len      帧长度
 * @param out      输出检测结果
 * @return 0=成功找到, -1=未找到
 */
int hsv_detect_ball(const uint8_t *frame, size_t len, det_result_t *out);

#endif
