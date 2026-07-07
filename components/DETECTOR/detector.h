#ifndef __DETECTOR_H__
#define __DETECTOR_H__

#include <stdint.h>
#include "follow.h"  /* 复用 det_result_t */

/** YOLO 检测结果（单个目标） */
typedef struct {
    float x;        /* 中心 x (0~1 归一化) */
    float y;        /* 中心 y */
    float w;        /* 宽度 */
    float h;        /* 高度 */
    float score;    /* 置信度 0~1 */
    int   class_id; /* 类别ID: 0=person, 1=pingpong_ball */
} yolo_box_t;

/** YOLO 检测结果集 */
typedef struct {
    yolo_box_t boxes[10];  /* 最多10个目标 */
    int count;             /* 实际检测到几个 */
} yolo_result_t;

/**
 * @brief 初始化 YOLO 模型
 *        加载模型文件到 PSRAM
 * @return 0=成功, -1=失败
 */
int detector_init(void);

/**
 * @brief 对 JPEG 帧执行 YOLO 检测
 * @param frame     JPEG 图像数据
 * @param len       数据长度
 * @param out       输出检测结果
 * @return 0=成功, -1=失败
 */
int detector_run(const uint8_t *frame, size_t len, yolo_result_t *out);

/**
 * @brief 将 YOLO 结果转换为 follow 控制用的 det_result_t
 * @param yolo       YOLO 检测结果
 * @param target_id  要跟随的目标类别 (0=人, 1=球)
 * @param det        输出给 follow_update 的格式
 * @return 0=找到目标, -1=未找到
 */
int detector_pick_target(yolo_result_t *yolo, int target_id, det_result_t *det);

#endif
