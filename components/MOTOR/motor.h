#ifndef __MOTOR_H__
#define __MOTOR_H__
#include <stdint.h>

/**
 * @brief 电机动作枚举
 */
typedef enum {
    MOTOR_STOP = 0,
    MOTOR_FORWARD,
    MOTOR_BACKWARD,
    MOTOR_TURN_LEFT,
    MOTOR_TURN_RIGHT
} motor_action_t;

/**
 * @brief 初始化 TB6612FNG 电机驱动
 *        配置方向引脚 + PWM
 */
void motor_init(void);

/**
 * @brief 前进
 * @param speed 0~1023
 */
void motor_forward(uint16_t speed);

/**
 * @brief 后退
 * @param speed 0~1023
 */
void motor_backward(uint16_t speed);

/**
 * @brief 原地左转（左轮后退，右轮前进）
 * @param speed 0~1023
 */
void motor_turn_left(uint16_t speed);

/**
 * @brief 原地右转（左轮前进，右轮后退）
 * @param speed 0~1023
 */
void motor_turn_right(uint16_t speed);

/**
 * @brief 停车（刹车模式：IN1=IN2=0）
 */
void motor_stop(void);

/**
 * @brief 精细控制左右轮独立调速
 * @param left_speed  -1023~1023（正=前进，负=后退，0=停止）
 * @param right_speed -1023~1023（正=前进，负=后退，0=停止）
 */
void motor_set_speed(int16_t left_speed, int16_t right_speed);

#endif
