#include "pwm.h"
#include "driver/ledc.h"

/* ========== 引脚与通道定义 ========== */
/* PWMA(GPIO1)→左轮, PWMB(GPIO21)→右轮 */
#define LEFT_MOTOR_PWM_GPIO     GPIO_NUM_1   /* PWMA — 左轮 */
#define RIGHT_MOTOR_PWM_GPIO    GPIO_NUM_21  /* PWMB — 右轮 */

#define PWM_TIMER               LEDC_TIMER_1
#define PWM_SPEED_MODE          LEDC_LOW_SPEED_MODE
#define PWM_CHANNEL_LEFT        LEDC_CHANNEL_0
#define PWM_CHANNEL_RIGHT       LEDC_CHANNEL_1
#define PWM_DUTY_RES            LEDC_TIMER_10_BIT  /* 0 ~ 1023 */
#define PWM_FREQ_HZ             1000

void pwm_init(void)
{
    /* 配置定时器（左右轮共用同一个定时器） */
    ledc_timer_config_t ledc_timer = {
        .clk_cfg        = LEDC_AUTO_CLK,
        .duty_resolution = PWM_DUTY_RES,
        .freq_hz        = PWM_FREQ_HZ,
        .speed_mode     = PWM_SPEED_MODE,
        .timer_num      = PWM_TIMER
    };
    ledc_timer_config(&ledc_timer);

    /* 左轮 PWM 通道 */
    ledc_channel_config_t left_ch = {
        .channel    = PWM_CHANNEL_LEFT,
        .duty       = 0,
        .flags.output_invert = 0,
        .gpio_num   = LEFT_MOTOR_PWM_GPIO,
        .hpoint     = 0,
        .intr_type  = LEDC_INTR_DISABLE,
        .speed_mode = PWM_SPEED_MODE,
        .timer_sel  = PWM_TIMER
    };
    ledc_channel_config(&left_ch);

    /* 右轮 PWM 通道 */
    ledc_channel_config_t right_ch = {
        .channel    = PWM_CHANNEL_RIGHT,
        .duty       = 0,
        .flags.output_invert = 0,
        .gpio_num   = RIGHT_MOTOR_PWM_GPIO,
        .hpoint     = 0,
        .intr_type  = LEDC_INTR_DISABLE,
        .speed_mode = PWM_SPEED_MODE,
        .timer_sel  = PWM_TIMER
    };
    ledc_channel_config(&right_ch);
}

void pwm_set_duty_left(uint16_t duty)
{
    ledc_set_duty(PWM_SPEED_MODE, PWM_CHANNEL_LEFT, duty);
    ledc_update_duty(PWM_SPEED_MODE, PWM_CHANNEL_LEFT);
}

void pwm_set_duty_right(uint16_t duty)
{
    ledc_set_duty(PWM_SPEED_MODE, PWM_CHANNEL_RIGHT, duty);
    ledc_update_duty(PWM_SPEED_MODE, PWM_CHANNEL_RIGHT);
}
