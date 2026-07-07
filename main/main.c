#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "LED.h"
#include "motor.h"
#include "camera.h"
#include "wifi_stream.h"
#include "follow.h"
#include "detector.h"

static const char *TAG = "MAIN";

/* ===== 检测模式选择 =====
 *   0 = HSV 颜色检测（白色乒乓球，模型就绪前使用）
 *   1 = YOLO 模型检测（需要先部署模型文件）
 */
#define USE_YOLO    0

void app_main(void)
{
    ESP_LOGI(TAG, "=================================");
    ESP_LOGI(TAG, "  ESP32 智能小车 — 视觉跟随");
    ESP_LOGI(TAG, "  检测模式: %s", USE_YOLO ? "YOLO" : "HSV");
    ESP_LOGI(TAG, "=================================");

    /* 初始化 */
    led_init();
    motor_init();
    follow_init();

    if (camera_init() != 0) {
        ESP_LOGE(TAG, "摄像头初始化失败");
    } else {
        ESP_LOGI(TAG, "摄像头就绪");
    }

#if USE_YOLO
    if (detector_init() != 0) {
        ESP_LOGE(TAG, "模型加载失败，切换 HSV 模式");
    }
#endif

    wifi_stream_start();

    gpio_set_level(GPIO_NUM_14, 1);
    vTaskDelay(pdMS_TO_TICKS(500));
    gpio_set_level(GPIO_NUM_14, 0);

    /* 跟随主循环 */
    det_result_t det;
    yolo_result_t yolo;
    size_t jpg_len = 0;
    uint8_t *jpg_buf = NULL;
    int lost_count = 0;
    int last_cx = 80, last_cy = 60;

    while (1) {
        /* 获取一帧图像 */
        jpg_buf = camera_capture(&jpg_len);
        if (!jpg_buf) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }

#if USE_YOLO
        /* YOLO 检测 */
        int found = -1;
        if (detector_run(jpg_buf, jpg_len, &yolo) == 0) {
            found = detector_pick_target(&yolo, 0, &det);  /* 0=跟人 */
        }
        camera_return_frame();
#else
        /* HSV 颜色检测（白色乒乓球） */
        int found = hsv_detect_ball(jpg_buf, jpg_len, &det);
        camera_return_frame();
#endif

        if (found == 0) {
            lost_count = 0;
            last_cx = det.cx;
            last_cy = det.cy;
            follow_update(&det, 160, 120);
            gpio_set_level(GPIO_NUM_14, 1);
        } else {
            lost_count++;
            if (lost_count < 5) {
                det.cx = last_cx;
                det.cy = last_cy;
                det.detected = 1;
                det.area = 8000;
                follow_update(&det, 160, 120);
            } else {
                det.detected = 0;
                follow_update(&det, 160, 120);
                gpio_set_level(GPIO_NUM_14, 0);
            }
        }

        vTaskDelay(pdMS_TO_TICKS(30));
    }
}
