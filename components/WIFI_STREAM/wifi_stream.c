#include "wifi_stream.h"
#include "camera.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include <string.h>

static const char *TAG = "WIFI_STREAM";
static char s_ip_addr[16] = {0};

/* ========== WiFi 配置 ========== */
#define USE_AP_MODE     1   /* 1=AP模式(ESP32自建热点), 0=STA模式(连家里WiFi) */
#define AP_SSID         "ESP32-Car"
#define AP_PASSWORD     "12345678"
#define AP_MAX_CONNECT  4

#define STA_SSID        "HONOR 500 Pro"
#define STA_PASSWORD    "cyb123456.789"

#define STREAM_BOUNDARY "123456789000000000000987654321"

/* ========== WiFi 初始化 ========== */
static void wifi_init(void)
{
    esp_netif_init();
    esp_event_loop_create_default();

    esp_err_t nvs_err = nvs_flash_init();
    if (nvs_err == ESP_ERR_NVS_NO_FREE_PAGES || nvs_err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS 需要擦除");
        nvs_flash_erase();
        nvs_flash_init();
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    if (USE_AP_MODE) {
        /* ---- AP 模式 ---- */
        esp_netif_create_default_wifi_ap();

        wifi_config_t wifi_config = {
            .ap = {
                .ssid = AP_SSID,
                .ssid_len = strlen(AP_SSID),
                .password = AP_PASSWORD,
                .max_connection = AP_MAX_CONNECT,
                .authmode = WIFI_AUTH_WPA2_PSK,
            },
        };
        esp_wifi_set_mode(WIFI_MODE_AP);
        esp_wifi_set_config(WIFI_IF_AP, &wifi_config);
        esp_wifi_start();

        strcpy(s_ip_addr, "192.168.4.1");
        ESP_LOGI(TAG, "AP 模式: %s / %s", AP_SSID, AP_PASSWORD);
    } else {
        /* ---- STA 模式 ---- */
        esp_netif_create_default_wifi_sta();
        esp_wifi_set_mode(WIFI_MODE_STA);
        wifi_config_t wifi_config = {
            .sta = {
                .ssid = STA_SSID,
                .password = STA_PASSWORD,
            },
        };
        esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
        esp_wifi_start();
        esp_wifi_connect();

        /* 等待 WiFi 连接成功（最多等 15 秒） */
        ESP_LOGI(TAG, "正在连接 WiFi: %s ...", STA_SSID);
        esp_netif_t *netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
        for (int i = 0; i < 30; i++) {
            vTaskDelay(pdMS_TO_TICKS(500));
            if (netif) {
                esp_netif_ip_info_t ip;
                esp_netif_get_ip_info(netif, &ip);
                if (ip.ip.addr != 0) {
                    esp_ip4addr_ntoa(&ip.ip, s_ip_addr, sizeof(s_ip_addr));
                    ESP_LOGI(TAG, "WiFi 已连接, IP: %s", s_ip_addr);
                    break;
                }
            }
        }
        if (s_ip_addr[0] == 0) {
            strcpy(s_ip_addr, "获取IP失败");
            ESP_LOGE(TAG, "WiFi 连接超时，请检查 SSID/密码");
        }
    }
}

/* ========== HTTP 请求处理 ========== */

/* ---- 首页 ---- */
static const char web_page[] =
    "<!DOCTYPE html><html><head>"
    "<meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>ESP32 Smart Car</title>"
    "<style>"
    "*{margin:0;padding:0;box-sizing:border-box}"
    "body{background:#111;color:#fff;font-family:system-ui,sans-serif;display:flex;flex-direction:column;align-items:center;margin:0;padding:10px}"
    "h1{margin:10px 0;font-size:1.8rem;color:#0af}"
    "#stream{width:100%;max-width:320px;border:2px solid #333;border-radius:8px;background:#000}"
    ".bar{display:flex;flex-wrap:wrap;gap:8px;padding:12px;justify-content:center}"
    "button{background:#333;color:#fff;border:1px solid #555;padding:8px 16px;border-radius:6px;cursor:pointer}"
    "button:hover{background:#555}"
    "#info{color:#888;font-size:13px;padding:8px}"
    "</style></head><body>"
    "<h1>📷 ESP32 智能小车</h1>"
    "<img id='stream' src='/stream'>"
    "<div class='bar'>"
    "<a href='/capture' download='photo.jpg' style='background:#333;color:#fff;border:1px solid #555;padding:8px 16px;border-radius:6px;cursor:pointer;text-decoration:none'>📸 拍照</a>"
    "<button onclick='fetch(\"/res?w=640&h=480\").then(r=>r.json()).then(d=>document.getElementById(\"info\").textContent=d.msg)'>640×480</button>"
    "<button onclick='fetch(\"/res?w=320&h=240\").then(r=>r.json()).then(d=>document.getElementById(\"info\").textContent=d.msg)'>320×240</button>"
    "<button onclick='fetch(\"/res?w=160&h=120\").then(r=>r.json()).then(d=>document.getElementById(\"info\").textContent=d.msg)'>160×120</button>"
    "</div><div id='info'>ESP32 Smart Car</div>"
    "</body></html>";

static esp_err_t index_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_sendstr(req, web_page);
    return ESP_OK;
}

/* ---- 状态 ---- */
static esp_err_t status_handler(httpd_req_t *req)
{
    char buf[256];
    snprintf(buf, sizeof(buf),
        "{\"ip\":\"%s\",\"status\":\"running\"}", s_ip_addr);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, buf);
    return ESP_OK;
}

/* ---- 拍照 ---- */
static esp_err_t capture_handler(httpd_req_t *req)
{
    size_t jpg_len = 0;
    uint8_t *jpg_buf = camera_capture(&jpg_len);
    if (!jpg_buf) {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Content-Disposition", "attachment; filename=capture.jpg");
    esp_err_t res = httpd_resp_send(req, (const char *)jpg_buf, jpg_len);
    camera_return_frame();
    return res;
}

/* ---- MJPEG 流 ---- */
static esp_err_t stream_handler(httpd_req_t *req)
{
    esp_err_t res;
    char part_buf[128];
    camera_fb_t *fb = NULL;

    httpd_resp_set_type(req, "multipart/x-mixed-replace;boundary=" STREAM_BOUNDARY);
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");

    while (1) {
        fb = esp_camera_fb_get();
        if (!fb) {
            vTaskDelay(pdMS_TO_TICKS(10));
            continue;
        }

        int hlen = snprintf(part_buf, sizeof(part_buf),
            "--" STREAM_BOUNDARY "\r\n"
            "Content-Type: image/jpeg\r\n"
            "Content-Length: %lu\r\n\r\n", (unsigned long)fb->len);

        res = httpd_resp_send_chunk(req, part_buf, hlen);
        if (res != ESP_OK) { esp_camera_fb_return(fb); break; }

        res = httpd_resp_send_chunk(req, (const char *)fb->buf, fb->len);
        esp_camera_fb_return(fb);
        fb = NULL;
        if (res != ESP_OK) break;

        vTaskDelay(pdMS_TO_TICKS(5));
    }

    return ESP_FAIL;
}

/* ---- 切换分辨率 ---- */
static esp_err_t resolution_handler(httpd_req_t *req)
{
    char buf[64], w_str[8], h_str[8];
    int w = 640, h = 480;

    if (httpd_req_get_url_query_str(req, buf, sizeof(buf)) == ESP_OK) {
        httpd_query_key_value(buf, "w", w_str, sizeof(w_str));
        httpd_query_key_value(buf, "h", h_str, sizeof(h_str));
        w = atoi(w_str);
        h = atoi(h_str);
    }

    framesize_t fs = FRAMESIZE_VGA;
    for (int i = 0; i < FRAMESIZE_INVALID; i++) {
        if (resolution[i].width == w && resolution[i].height == h) {
            fs = (framesize_t)i;
            break;
        }
    }

    sensor_t *sensor = camera_get_sensor();
    if (sensor) sensor->set_framesize(sensor, fs);

    char json[96];
    snprintf(json, sizeof(json), "{\"status\":\"ok\",\"msg\":\"%dx%d\"}", w, h);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, json);
    return ESP_OK;
}

/* ========== HTTP 服务器 ========== */
static void http_server_start(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 8;
    config.lru_purge_enable = true;
    config.stack_size = 8192;

    httpd_handle_t server = NULL;
    if (httpd_start(&server, &config) != ESP_OK) {
        ESP_LOGE(TAG, "HTTP 服务器启动失败");
        return;
    }

    httpd_uri_t uris[] = {
        { .uri = "/",        .method = HTTP_GET, .handler = index_handler },
        { .uri = "/stream",  .method = HTTP_GET, .handler = stream_handler },
        { .uri = "/capture", .method = HTTP_GET, .handler = capture_handler },
        { .uri = "/status",  .method = HTTP_GET, .handler = status_handler },
        { .uri = "/res",     .method = HTTP_GET, .handler = resolution_handler },
    };
    for (int i = 0; i < sizeof(uris)/sizeof(uris[0]); i++)
        httpd_register_uri_handler(server, &uris[i]);

    ESP_LOGI(TAG, "HTTP 服务器已启动: http://%s", s_ip_addr);
}

/* ============================================================ */

void wifi_stream_start(void)
{
    wifi_init();
    http_server_start();
}

const char *wifi_stream_get_ip(void)
{
    return s_ip_addr;
}
