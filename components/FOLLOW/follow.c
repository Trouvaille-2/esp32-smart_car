#include "follow.h"
#include "motor.h"
#include "esp_log.h"
#include <math.h>

static const char *TAG = "FOLLOW";

/* ========== 控制参数（可调） ========== */
#define DEAD_ZONE       20      /* 中心死区(像素)，防抖动 */
#define SPEED_MIN       200     /* 最低速度 */
#define SPEED_MAX       800     /* 最高速度 */
#define AREA_CLOSE      12000   /* 面积大于此 → 目标太近 */
#define AREA_FAR        2000    /* 面积小于此 → 目标太远 */
#define TURN_GAIN       3       /* 转向灵敏度 */
#define CENTER_X        80      /* QQVGA 画面中心 x */
#define CENTER_Y        60      /* QQVGA 画面中心 y */

void follow_init(void)
{
    ESP_LOGI(TAG, "跟随控制已初始化");
    ESP_LOGI(TAG, "死区: %dpx, 速度范围: %d~%d", DEAD_ZONE, SPEED_MIN, SPEED_MAX);
}

void follow_update(det_result_t *det, int frame_w, int frame_h)
{
    if (!det || !det->detected) {
        /* 目标丢失 → 停车 */
        motor_stop();
        return;
    }

    int cx = det->cx;
    int area = det->area;
    int center_x = frame_w / 2;

    /* ====== 转向控制 ====== */
    int dx = cx - center_x;    /* 偏差: 正=偏右, 负=偏左 */
    int left_speed, right_speed;

    if (abs(dx) < DEAD_ZONE) {
        /* 在死区内 → 直行 */
        left_speed = SPEED_MAX;
        right_speed = SPEED_MAX;
    } else {
        /* 差速转向：偏差越大，转速差越大 */
        int turn = (abs(dx) - DEAD_ZONE) * TURN_GAIN;
        if (turn > SPEED_MAX) turn = SPEED_MAX;

        if (dx > 0) {
            /* 目标偏右 → 左轮快、右轮慢 → 右转 */
            left_speed = SPEED_MAX;
            right_speed = SPEED_MAX - turn;
            if (right_speed < 0) right_speed = 0;
        } else {
            /* 目标偏左 → 右轮快、左轮慢 → 左转 */
            right_speed = SPEED_MAX;
            left_speed = SPEED_MAX - turn;
            if (left_speed < 0) left_speed = 0;
        }
    }

    /* ====== 速度控制 ====== */
    int base_speed = SPEED_MAX;
    if (area > AREA_CLOSE) {
        /* 太近了 → 减速或后退 */
        base_speed = SPEED_MIN;
    } else if (area > AREA_FAR) {
        /* 距离适中 → 按比例调速 */
        base_speed = SPEED_MIN + (SPEED_MAX - SPEED_MIN) *
                    (AREA_CLOSE - area) / (AREA_CLOSE - AREA_FAR);
    }
    /* 远 → 保持 SPEED_MAX */

    /* 限幅 */
    left_speed = (left_speed * base_speed) / SPEED_MAX;
    right_speed = (right_speed * base_speed) / SPEED_MAX;
    if (left_speed < 0) left_speed = 0;
    if (right_speed < 0) right_speed = 0;

    motor_set_speed(left_speed, right_speed);
}

/* ========== HSV 颜色检测（乒乓球） ========== */

#include "esp_camera.h"
#include "img_converters.h"

/* 白色 HSV 阈值范围 (乒乓球) - 极严格 */
#define WHITE_V_MIN     240     /* 极亮才算 */
#define WHITE_S_MAX     15      /* 几乎无颜色 */
#define MIN_PX          30      /* 至少30个白点才认 */
#define MAX_SPREAD      35      /* 散布范围 ≤35px (球必须是紧凑的) */

int hsv_detect_ball(const uint8_t *frame, size_t len, det_result_t *out)
{
    if (!frame || !out) return -1;

    /* JPEG → RGB888 */
    uint8_t *rgb_buf = malloc(160 * 120 * 3);
    if (!rgb_buf) return -1;

    if (!fmt2rgb888(frame, len, PIXFORMAT_JPEG, rgb_buf)) {
        free(rgb_buf);
        return -1;
    }

    int width = 160, height = 120;
    int total_px = 0, sum_x = 0, sum_y = 0;
    int min_x = width, max_x = 0, min_y = height, max_y = 0;

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int idx = (y * width + x) * 3;
            uint8_t r = rgb_buf[idx];
            uint8_t g = rgb_buf[idx + 1];
            uint8_t b = rgb_buf[idx + 2];

            uint8_t max_rgb = (r > g) ? (r > b ? r : b) : (g > b ? g : b);
            uint8_t min_rgb = (r < g) ? (r < b ? r : b) : (g < b ? g : b);

            if (max_rgb < WHITE_V_MIN) continue;
            if ((max_rgb - min_rgb) > WHITE_S_MAX) continue;

            total_px++;
            sum_x += x;
            sum_y += y;
            if (x < min_x) min_x = x;
            if (x > max_x) max_x = x;
            if (y < min_y) min_y = y;
            if (y > max_y) max_y = y;
        }
    }

    free(rgb_buf);

    if (total_px < MIN_PX) {
        out->detected = 0;
        return -1;
    }

    /* 检查散布范围：白点不能太分散（防止认白墙） */
    int spread_w = max_x - min_x;
    int spread_h = max_y - min_y;
    if (spread_w > MAX_SPREAD || spread_h > MAX_SPREAD) {
        out->detected = 0;
        return -1;
    }
    /* 形状检查：宽高比不能太悬殊（球应该是圆的） */
    int ratio = (spread_w > spread_h) ? (spread_w * 100 / spread_h) : (spread_h * 100 / spread_w);
    if (ratio > 200) {  /* 长条形的不要 */
        out->detected = 0;
        return -1;
    }

    out->cx = sum_x / total_px;
    out->cy = sum_y / total_px;
    out->area = (max_x - min_x) * (max_y - min_y);
    out->detected = 1;

    ESP_LOGD(TAG, "球: (%d,%d) area=%d px=%d",
             out->cx, out->cy, out->area, total_px);
    return 0;
}
