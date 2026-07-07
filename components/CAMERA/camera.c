#include "camera.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "CAMERA";
static camera_fb_t *s_fb = NULL;

/* ========== ESP32-S3-CAM N16R8 引脚定义 ========== */
#define CAM_PIN_PWDN    -1
#define CAM_PIN_RESET   -1
#define CAM_PIN_XCLK    15
#define CAM_PIN_SIOD    4
#define CAM_PIN_SIOC    5
#define CAM_PIN_D7      16
#define CAM_PIN_D6      17
#define CAM_PIN_D5      18
#define CAM_PIN_D4      12
#define CAM_PIN_D3      10
#define CAM_PIN_D2      8
#define CAM_PIN_D1      9
#define CAM_PIN_D0      11
#define CAM_PIN_VSYNC   6
#define CAM_PIN_HREF    7
#define CAM_PIN_PCLK    13

/** 基础摄像头配置（运行时可能根据 PSRAM 调整） */
static camera_config_t camera_cfg = {
    .pin_pwdn     = CAM_PIN_PWDN,
    .pin_reset    = CAM_PIN_RESET,
    .pin_xclk     = CAM_PIN_XCLK,
    .pin_sscb_sda = CAM_PIN_SIOD,
    .pin_sscb_scl = CAM_PIN_SIOC,
    .pin_d7       = CAM_PIN_D7,
    .pin_d6       = CAM_PIN_D6,
    .pin_d5       = CAM_PIN_D5,
    .pin_d4       = CAM_PIN_D4,
    .pin_d3       = CAM_PIN_D3,
    .pin_d2       = CAM_PIN_D2,
    .pin_d1       = CAM_PIN_D1,
    .pin_d0       = CAM_PIN_D0,
    .pin_vsync    = CAM_PIN_VSYNC,
    .pin_href     = CAM_PIN_HREF,
    .pin_pclk     = CAM_PIN_PCLK,
    .xclk_freq_hz = 10000000,   /* 10MHz - 降低时钟防止溢出 */
    .ledc_timer   = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,
    .pixel_format = PIXFORMAT_JPEG,
    .frame_size   = FRAMESIZE_QQVGA,    /* 160x120 保证稳定 */
    .jpeg_quality = 15,
    .fb_count     = 2,
    .grab_mode    = CAMERA_GRAB_WHEN_EMPTY,
};

/** 当前使用的帧尺寸（供 WIFI_STREAM 获取宽高） */
static framesize_t s_current_fs = FRAMESIZE_QQVGA;

int camera_init(void)
{
    /* 检测 PSRAM */
    size_t psram_size = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    bool psram_ok = (psram_size > 0);
    ESP_LOGI(TAG, "PSRAM 大小: %u bytes %s", psram_size, psram_ok ? "✅" : "❌");

    if (psram_ok) {
        camera_cfg.fb_location = CAMERA_FB_IN_PSRAM;
        camera_cfg.frame_size  = FRAMESIZE_QQVGA;
        camera_cfg.jpeg_quality = 15;
        camera_cfg.fb_count    = 3;
    } else {
        ESP_LOGW(TAG, "PSRAM 不可用，降级到 QQVGA (160×120)");
        camera_cfg.fb_location = CAMERA_FB_IN_DRAM;
        camera_cfg.frame_size  = FRAMESIZE_QQVGA;
        camera_cfg.jpeg_quality = 8;
        camera_cfg.fb_count    = 1;
    }
    s_current_fs = camera_cfg.frame_size;

    esp_err_t err = esp_camera_init(&camera_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "摄像头初始化失败: %s", esp_err_to_name(err));
        return -1;
    }

    /* 配置传感器参数 */
    sensor_t *sensor = esp_camera_sensor_get();
    if (sensor) {
        sensor->set_quality(sensor, 15);       /* 压缩比 */
        sensor->set_framesize(sensor, FRAMESIZE_QQVGA);
        sensor->set_brightness(sensor, 0);     /* 默认亮度 */
        sensor->set_saturation(sensor, 0);     /* 默认饱和度 */
        sensor->set_ae_level(sensor, 0);       /* 自动曝光 */
        sensor->set_agc_gain(sensor, 0);       /* 自动增益 */

        camera_sensor_info_t *info = esp_camera_sensor_get_info(&sensor->id);
        ESP_LOGI(TAG, "传感器: %s", info ? info->name : "未知");
        ESP_LOGI(TAG, "分辨率: %dx%d",
                 resolution[sensor->status.framesize].width,
                 resolution[sensor->status.framesize].height);
    }

    /* 等待传感器稳定 */
    vTaskDelay(pdMS_TO_TICKS(200));

    ESP_LOGI(TAG, "摄像头初始化成功");
    return 0;
}

uint8_t *camera_capture(size_t *out_len)
{
    s_fb = esp_camera_fb_get();
    if (!s_fb) {
        ESP_LOGE(TAG, "拍照失败");
        *out_len = 0;
        return NULL;
    }
    *out_len = s_fb->len;
    return s_fb->buf;
}

void camera_return_frame(void)
{
    if (s_fb) {
        esp_camera_fb_return(s_fb);
        s_fb = NULL;
    }
}

sensor_t *camera_get_sensor(void)
{
    return esp_camera_sensor_get();
}

void camera_get_frame_size(uint16_t *width, uint16_t *height)
{
    if (s_current_fs < FRAMESIZE_INVALID) {
        *width  = resolution[s_current_fs].width;
        *height = resolution[s_current_fs].height;
    } else {
        *width = *height = 0;
    }
}
