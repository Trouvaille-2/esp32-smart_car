#include "motor.h"
#include "pwm.h"
#include "driver/gpio.h"

/* ========== 方向控制引脚 ========== */
#define AIN1_GPIO   GPIO_NUM_2   /* 左轮方向1 */
#define AIN2_GPIO   GPIO_NUM_3   /* 左轮方向2 */

/* ESP32-S3-CAM N16R8:
 *   GPIO6/7 被摄像头 VSYNC/HREF 占用，改用 GPIO39/40 */
#define BIN1_GPIO   GPIO_NUM_39  /* 右轮方向1 */
#define BIN2_GPIO   GPIO_NUM_40  /* 右轮方向2 */

/* ========== 方向引脚掩码 ========== */
#define DIR_PIN_MASK  ((1ULL << AIN1_GPIO) | (1ULL << AIN2_GPIO) | \
                       (1ULL << BIN1_GPIO) | (1ULL << BIN2_GPIO))

/*
 * TB6612FNG 真值表:
 *   IN1 IN2     状态
 *    0   0     停止（滑行）
 *    0   1     正转（前进）
 *    1   0     反转（后退）
 *    1   1     刹车
 */

/* ---------- 左轮方向 ---------- */
static inline void left_dir_forward(void) {
    gpio_set_level(AIN1_GPIO, 0);
    gpio_set_level(AIN2_GPIO, 1);
}

static inline void left_dir_backward(void) {
    gpio_set_level(AIN1_GPIO, 1);
    gpio_set_level(AIN2_GPIO, 0);
}

static inline void left_dir_stop(void) {
    gpio_set_level(AIN1_GPIO, 0);
    gpio_set_level(AIN2_GPIO, 0);
}

/* ---------- 右轮方向 ---------- */
static inline void right_dir_forward(void) {
    gpio_set_level(BIN1_GPIO, 0);
    gpio_set_level(BIN2_GPIO, 1);
}

static inline void right_dir_backward(void) {
    gpio_set_level(BIN1_GPIO, 1);
    gpio_set_level(BIN2_GPIO, 0);
}

static inline void right_dir_stop(void) {
    gpio_set_level(BIN1_GPIO, 0);
    gpio_set_level(BIN2_GPIO, 0);
}

/* ---------- 速度限幅 ---------- */
static inline uint16_t clamp_speed(int16_t speed) {
    if (speed > 1023) return 1023;
    if (speed < 0)    return 0;
    return (uint16_t)speed;
}

/* ============================================================
 *  公开接口
 * ============================================================ */

void motor_init(void)
{
    /* 配置方向引脚为推挽输出 */
    gpio_config_t dir_cfg = {
        .pin_bit_mask = DIR_PIN_MASK,
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE
    };
    gpio_config(&dir_cfg);

    /* 初始化 PWM */
    pwm_init();

    /* 初始状态：停止 */
    motor_stop();
}

void motor_forward(uint16_t speed)
{
    left_dir_forward();
    right_dir_forward();
    pwm_set_duty_left(clamp_speed(speed));
    pwm_set_duty_right(clamp_speed(speed));
}

void motor_backward(uint16_t speed)
{
    left_dir_backward();
    right_dir_backward();
    pwm_set_duty_left(clamp_speed(speed));
    pwm_set_duty_right(clamp_speed(speed));
}

void motor_turn_left(uint16_t speed)
{
    left_dir_backward();   /* 左轮后退 */
    right_dir_forward();   /* 右轮前进 */
    pwm_set_duty_left(clamp_speed(speed));
    pwm_set_duty_right(clamp_speed(speed));
}

void motor_turn_right(uint16_t speed)
{
    left_dir_forward();    /* 左轮前进 */
    right_dir_backward();  /* 右轮后退 */
    pwm_set_duty_left(clamp_speed(speed));
    pwm_set_duty_right(clamp_speed(speed));
}

void motor_stop(void)
{
    left_dir_stop();
    right_dir_stop();
    pwm_set_duty_left(0);
    pwm_set_duty_right(0);
}

void motor_set_speed(int16_t left_speed, int16_t right_speed)
{
    /* ---- 左轮 ---- */
    if (left_speed > 0) {
        left_dir_forward();
        pwm_set_duty_left(clamp_speed(left_speed));
    } else if (left_speed < 0) {
        left_dir_backward();
        pwm_set_duty_left(clamp_speed(-left_speed));
    } else {
        left_dir_stop();
        pwm_set_duty_left(0);
    }

    /* ---- 右轮 ---- */
    if (right_speed > 0) {
        right_dir_forward();
        pwm_set_duty_right(clamp_speed(right_speed));
    } else if (right_speed < 0) {
        right_dir_backward();
        pwm_set_duty_right(clamp_speed(-right_speed));
    } else {
        right_dir_stop();
        pwm_set_duty_right(0);
    }
}
