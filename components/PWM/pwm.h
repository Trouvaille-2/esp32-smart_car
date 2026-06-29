#ifndef __PWM_H__
#define __PWM_H__
#include <stdint.h>

/**
 * @brief 初始化PWM定时器及左右两个通道
 *        左轮 → GPIO1 (LEDC_CHANNEL_0)
 *        右轮 → GPIO5 (LEDC_CHANNEL_1)
 *        分辨率 10-bit (0~1023), 频率 1kHz
 */
void pwm_init(void);

/**
 * @brief 设置左轮PWM占空比
 * @param duty 0~1023 (0=停止, 1023=全速)
 */
void pwm_set_duty_left(uint16_t duty);

/**
 * @brief 设置右轮PWM占空比
 * @param duty 0~1023 (0=停止, 1023=全速)
 */
void pwm_set_duty_right(uint16_t duty);

#endif
