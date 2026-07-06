#include "camera.h"
#include "esp_camera.h"
#include "esp_log.h"

static const char *TAG = "CAMERA";

/* 保存当前帧指针，用于释放 */
static camera_fb_t *s_fb = NULL;

/* ========== ESP32-S3-CAM N16R8 引脚定义 ========== */
#define CAM_PIN_PWDN    -1      /* 没有电源管理 */
#define CAM_PIN_RESET   -1      /* 软件复位 */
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

/* 摄像头配置 */
static const camera_config_t camera_cfg = {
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

    .xclk_freq_hz = 20000000,               /* XCLK 20MHz */
    .ledc_timer   = LEDC_TIMER_0,           /* 与电机 PWM (TIMER_1) 互不冲突 */
    .ledc_channel = LEDC_CHANNEL_0,

    .pixel_format = PIXFORMAT_JPEG,         /* JPEG 输出 */
    .frame_size   = FRAMESIZE_QVGA,         /* 320x240，兼顾画质与帧率 */
    .jpeg_quality = 12,                     /* 0~63，越小质量越高 */
    .fb_count     = 2,                      /* 双缓冲，提高流畅度 */
    .fb_location  = CAMERA_FB_IN_PSRAM,     /* 8MB PSRAM 放图像 */
    .grab_mode    = CAMERA_GRAB_WHEN_EMPTY, /* 有缓冲区空闲时才抓取 */
};

int camera_init(void)
{
    esp_err_t err = esp_camera_init(&camera_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "摄像头初始化失败: %s", esp_err_to_name(err));
        return -1;
    }
    ESP_LOGI(TAG, "OV2640 初始化成功 (QVGA/JPEG)");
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

void camera_deinit(void)
{
    esp_camera_deinit();
    ESP_LOGI(TAG, "摄像头已关闭");
}
