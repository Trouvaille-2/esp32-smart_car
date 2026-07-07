idf_component_register(
    SRCS "wifi_stream.c"
    INCLUDE_DIRS "."
    REQUIRES CAMERA esp_wifi esp_http_server nvs_flash esp_event esp_netif lwip esp_timer
)
