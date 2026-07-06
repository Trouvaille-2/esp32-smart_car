#include "wifi_stream.h"
#include "camera.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_http_server.h"
#include <string.h>

static const char *TAG = "WIFI_STREAM";
static char s_ip_addr[16] = {0};

/* ========== WiFi AP 配置 ========== */
#define WIFI_SSID       "ESP32-Car"
#define WIFI_PASS       "12345678"
#define WIFI_MAX_CONN   4

/* ========== MJPEG 流参数 ========== */
#define STREAM_BOUNDARY "frame"
#define STREAM_PART     "--" STREAM_BOUNDARY "\r\n" \
                        "Content-Type: image/jpeg\r\n" \
                        "Content-Length: %u\r\n\r\n"

/* ---------- WiFi 初始化 ---------- */
static void wifi_ap_init(void)
{
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    wifi_config_t wifi_cfg = {
        .ap = {
            .ssid           = WIFI_SSID,
            .ssid_len       = strlen(WIFI_SSID),
            .password       = WIFI_PASS,
            .max_connection = WIFI_MAX_CONN,
            .authmode       = WIFI_AUTH_WPA2_PSK,
        },
    };
    esp_wifi_set_mode(WIFI_MODE_AP);
    esp_wifi_set_config(WIFI_IF_AP, &wifi_cfg);
    esp_wifi_start();

    /* 获取 AP 的 IP */
    esp_netif_t *ap_netif = esp_netif_get_handle_from_ifkey("AP_DEF");
    if (ap_netif) {
        esp_netif_ip_info_t ip_info;
        esp_netif_get_ip_info(ap_netif, &ip_info);
        esp_ip4addr_ntoa(&ip_info.ip, s_ip_addr, sizeof(s_ip_addr));
    } else {
        strcpy(s_ip_addr, "192.168.4.1");
    }

    ESP_LOGI(TAG, "WiFi AP 已启动: SSID=%s, IP=%s", WIFI_SSID, s_ip_addr);
}

/* ---------- MJPEG 流处理 ---------- */
static esp_err_t stream_handler(httpd_req_t *req)
{
    esp_err_t err;
    char part_buf[128];

    /* 设置响应头: multipart/x-mixed-replace */
    err = httpd_resp_set_type(req, "multipart/x-mixed-replace;boundary=" STREAM_BOUNDARY);
    if (err != ESP_OK) return err;

    /* 不停发送 JPEG 帧 */
    while (true) {
        size_t jpg_len = 0;
        uint8_t *jpg_buf = camera_capture(&jpg_len);
        if (!jpg_buf || jpg_len == 0) {
            ESP_LOGW(TAG, "获取图像失败");
            continue;
        }

        /* 发送 multipart 边界头 */
        int part_len = snprintf(part_buf, sizeof(part_buf), STREAM_PART, jpg_len);
        err = httpd_resp_send_chunk(req, part_buf, part_len);
        if (err != ESP_OK) break;

        /* 发送 JPEG 数据 */
        err = httpd_resp_send_chunk(req, (const char *)jpg_buf, jpg_len);
        camera_return_frame();
        if (err != ESP_OK) break;

        /* 粗略控制帧率 */
        vTaskDelay(pdMS_TO_TICKS(50));  // ~20 FPS 上限
    }

    ESP_LOGI(TAG, "客户端断开连接");
    return ESP_FAIL;
}

/* ---------- 首页 HTML ---------- */
static const char index_html[] =
    "<!DOCTYPE html>"
    "<html><head>"
    "<meta charset='utf-8'>"
    "<title>ESP32 Smart Car</title>"
    "<style>"
    "body{background:#111;color:#fff;text-align:center;font-family:Arial;margin-top:20px}"
    "img{border:3px solid #333;border-radius:8px;max-width:100%}"
    "h1{color:#0f0}"
    "</style>"
    "</head><body>"
    "<h1>ESP32 智能小车</h1>"
    "<p>摄像头实时画面</p>"
    "<img src='/stream'>"
    "</body></html>";

static esp_err_t index_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, index_html, strlen(index_html));
    return ESP_OK;
}

/* ---------- HTTP 服务器 ---------- */
static void http_server_start(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 4;
    config.lru_purge_enable = true;
    config.stack_size       = 8192;

    httpd_handle_t server = NULL;
    if (httpd_start(&server, &config) != ESP_OK) {
        ESP_LOGE(TAG, "HTTP 服务器启动失败");
        return;
    }

    httpd_uri_t uri_index = {
        .uri       = "/",
        .method    = HTTP_GET,
        .handler   = index_handler,
    };
    httpd_register_uri_handler(server, &uri_index);

    httpd_uri_t uri_stream = {
        .uri       = "/stream",
        .method    = HTTP_GET,
        .handler   = stream_handler,
    };
    httpd_register_uri_handler(server, &uri_stream);

    ESP_LOGI(TAG, "HTTP 服务器已启动: http://%s", s_ip_addr);
}

/* ============================================================ */

void wifi_stream_start(void)
{
    wifi_ap_init();
    http_server_start();
}

const char *wifi_stream_get_ip(void)
{
    return s_ip_addr;
}
