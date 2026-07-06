#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "LED.h"
#include "motor.h"
#include "camera.h"
#include "wifi_stream.h"

static const char *TAG = "MAIN";

/* ========== 测试参数 ========== */
#define TEST_SPEED      600
#define TEST_INTERVAL   5000

typedef struct {
    const char *name;
    void (*action)(uint16_t);
    uint16_t speed;
} test_step_t;

static const test_step_t test_sequence[] = {
    { "前进",    motor_forward,   TEST_SPEED },
    { "后退",    motor_backward,  TEST_SPEED },
    { "左转",    motor_turn_left, TEST_SPEED },
    { "右转",    motor_turn_right,TEST_SPEED },
    { "停止",    NULL,            0          },
};

static void run_test_sequence(void)
{
    for (size_t i = 0; i < sizeof(test_sequence) / sizeof(test_sequence[0]); i++) {
        printf("[%s]\n", test_sequence[i].name);
        if (test_sequence[i].action)
            test_sequence[i].action(test_sequence[i].speed);
        else
            motor_stop();
        vTaskDelay(pdMS_TO_TICKS(TEST_INTERVAL));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "=================================");
    ESP_LOGI(TAG, "  ESP32 智能小车 — 摄像头+电机");
    ESP_LOGI(TAG, "=================================");

    /* ---- 初始化硬件 ---- */
    led_init();
    motor_init();

    /* ---- 初始化摄像头 ---- */
    if (camera_init() != 0) {
        ESP_LOGE(TAG, "摄像头初始化失败，跳过摄像头功能");
    } else {
        ESP_LOGI(TAG, "摄像头就绪");
    }

    /* ---- 启动 WiFi 图传 ---- */
    wifi_stream_start();

    /* ---- LED 亮 1 秒提示启动完成 ---- */
    gpio_set_level(GPIO_NUM_14, 1);
    vTaskDelay(pdMS_TO_TICKS(1000));
    gpio_set_level(GPIO_NUM_14, 0);

    /* ---- 主循环：电机测试 ---- */
    while (1) {
        printf("\n--- 开始一轮测试 ---\n");
        run_test_sequence();

        for (int i = 0; i < 3; i++) {
            gpio_toggle(GPIO_NUM_14);
            vTaskDelay(pdMS_TO_TICKS(300));
        }
        gpio_set_level(GPIO_NUM_14, 0);
    }
}
