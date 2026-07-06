idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES LED PWM MOTOR CAMERA WIFI_STREAM
)
