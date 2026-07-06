#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "LED.h"
#include "motor.h"
#include "camera.h"
#include "wifi_stream.h"

/* ========== 测试参数 ========== */
#define TEST_SPEED      600     /* 占空比 0~1023，600 ≈ 60% 速度 */
#define TEST_INTERVAL   2000    /* 每个动作持续 2 秒 (ms) */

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
    { "■ 停止",    NULL,            0          },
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
    /* ---- 显示启动信息 ---- */
    printf("\n=================================\n");
    printf("  ESP32 智能小车 — 摄像头+电机\n");
    printf("=================================\n\n");

    /* ---- 初始化 ---- */
    led_init();
    motor_init();

    /* 初始化摄像头 */
    if (camera_init() != 0) {
        printf("❌ 摄像头初始化失败，继续运行（无画面）\n");
    } else {
        printf("✅ 摄像头就绪\n");
    }

    /* 启动 WiFi AP + 图传 */
    wifi_stream_start();
    printf("📡 电脑连接 WiFi: ESP32-Car\n");
    printf("🌐 浏览器打开: http://%s\n", wifi_stream_get_ip());

    /* 初始化成功后亮灯 1 秒 */
    gpio_set_level(GPIO_NUM_14, 1);
    vTaskDelay(pdMS_TO_TICKS(1000));
    gpio_set_level(GPIO_NUM_14, 0);

    /* ---- 主循环：电机测试 + LED 心跳 ---- */
    while (1) {
        printf("\n--- 开始一轮测试 ---\n");
        run_test_sequence();

        /* LED 闪烁 3 次提示完成一轮 */
        for (int i = 0; i < 3; i++) {
            gpio_toggle(GPIO_NUM_14);
            vTaskDelay(pdMS_TO_TICKS(300));
        }
        gpio_set_level(GPIO_NUM_14, 0);
    }
}
