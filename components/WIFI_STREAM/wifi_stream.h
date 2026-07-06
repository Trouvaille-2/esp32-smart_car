#ifndef __WIFI_STREAM_H__
#define __WIFI_STREAM_H__

/**
 * @brief 启动 WiFi + HTTP 图传服务器
 *        默认 AP 模式，SSID: ESP32-Car，密码: 12345678
 *        电脑连接后，浏览器访问 http://192.168.4.1 即可查看画面
 */
void wifi_stream_start(void);

/**
 * @brief 获取本机 IP 地址
 */
const char *wifi_stream_get_ip(void);

#endif
