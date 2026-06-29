#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "LED.h"
#include "motor.h"

/* ========== 测试参数 ========== */
#define TEST_SPEED      600     /* 占空比 0~1023，600 ≈ 60% 速度 */
#define TEST_INTERVAL   2000    /* 每个动作持续 2 秒 (ms) */
#define LOOP_INTERVAL   500     /* LED 闪烁间隔 (ms) */

/* 指示灯 GPIO14 (ESP32-S3-CAM 空闲引脚) */
#define LED_GPIO        GPIO_NUM_14

/* 测试动作列表 */
typedef struct {
    const char *name;
    void (*action)(uint16_t);
    uint16_t speed;
} test_step_t;

static const test_step_t test_sequence[] = {
    { "▶ 前进",    motor_forward,   TEST_SPEED },
    { "◀ 后退",    motor_backward,  TEST_SPEED },
    { "↺ 左转",    motor_turn_left, TEST_SPEED },
    { "↻ 右转",    motor_turn_right,TEST_SPEED },
    { "■ 停止",    NULL,            0          },   /* NULL = motor_stop */
};

static void run_test_sequence(void)
{
    for (size_t i = 0; i < sizeof(test_sequence) / sizeof(test_sequence[0]); i++) {
        printf("[%s]\n", test_sequence[i].name);

        if (test_sequence[i].action != NULL) {
            test_sequence[i].action(test_sequence[i].speed);
        } else {
            motor_stop();
        }

        vTaskDelay(pdMS_TO_TICKS(TEST_INTERVAL));
    }
}

void app_main(void)
{
    /* ---- 初始化 ---- */
    led_init();
    motor_init();

    printf("\n=================================\n");
    printf("  ESP32 智能小车 — 电机测试\n");
    printf("=================================\n\n");

    /* ---- 主循环 ---- */
    while (1) {
        printf("\n--- 开始一轮测试 ---\n");
        run_test_sequence();

        /* 测试结束后，LED 快速闪烁提示完成一轮 */
        for (int i = 0; i < 5; i++) {
            gpio_toggle(LED_GPIO);
            vTaskDelay(pdMS_TO_TICKS(LOOP_INTERVAL));
        }
    }
}
