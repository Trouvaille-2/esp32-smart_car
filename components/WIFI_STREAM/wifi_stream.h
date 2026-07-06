#ifndef __WIFI_STREAM_H__
#define __WIFI_STREAM_H__

/**
 * @brief 启动 WiFi AP + MJPEG 图传服务器
 *        电脑连接 WiFi "ESP32-Car" 后，
 *        浏览器访问 http://192.168.4.1 即可看到摄像头画面
 */
void wifi_stream_start(void);

/**
 * @brief 获取当前 WiFi AP 的 IP 地址
 */
const char *wifi_stream_get_ip(void);

#endif
