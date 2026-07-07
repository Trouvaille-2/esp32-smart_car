#include "detector.h"
#include "esp_log.h"
#include "esp_heap_caps.h"

static const char *TAG = "DETECTOR";

/* YOLO 模型输入参数（根据你的模型调整） */
#define MODEL_INPUT_W       192     /* 模型输入宽度 */
#define MODEL_INPUT_H       192     /* 模型输入高度 */
#define MODEL_CLASSES       2       /* 类别数: person, pingpong_ball */
#define CONF_THRESHOLD      0.5f    /* 置信度阈值 */
#define NMS_THRESHOLD       0.45f   /* NMS 阈值 */

/* 类别名称（用于日志） */
static const char *CLASS_NAMES[] = {
    "person",
    "pingpong_ball"
};

/* ===== 模型推理引擎（待填充） =====
 *
 * 模型部署方式选择（二选一）:
 *
 * 方案A: TensorFlow Lite Micro
 *   ① idf.py add-dependency "espressif/esp-tflite-micro"
 *   ② 将量化后的 .tflite 放到 main/model/ 目录
 *   ③ 在 CMakeLists.txt 中嵌入模型文件
 *   ④ 用 tflite::MicroInterpreter 加载推理
 *
 * 方案B: ESP-DL (乐鑫官方深度学习库)
 *   ① idf.py add-dependency "espressif/esp-dl"
 *   ② 将模型转为 ESP-DL 格式
 *   ③ 使用 NN 类加载推理
 *
 * 下方为 TFLite Micro 的代码示例框架
 * ==================================== */

// #include "tensorflow/lite/micro/all_ops_resolver.h"
// #include "tensorflow/lite/micro/micro_interpreter.h"
// #include "tensorflow/lite/schema/schema_generated.h"

// /* 模型文件: 编译时嵌入到 Flash */
// extern const unsigned char yolo_model_data[];
// extern const unsigned int yolo_model_data_len;

// static tflite::MicroInterpreter *s_interpreter = NULL;
// static uint8_t *s_tensor_arena = NULL;       /* PSRAM 中的推理缓冲区 */
// static const int TENSOR_ARENA_SIZE = 500 * 1024;  /* 500KB */

int detector_init(void)
{
    ESP_LOGI(TAG, "==================================");
    ESP_LOGI(TAG, "  YOLO 检测器框架已就绪");
    ESP_LOGI(TAG, "  输入: %dx%d, 类别: %d",
             MODEL_INPUT_W, MODEL_INPUT_H, MODEL_CLASSES);
    ESP_LOGI(TAG, "==================================");
    ESP_LOGI(TAG, "等待模型文件部署...");
    ESP_LOGI(TAG, "模型文件放 main/model/ 目录");
    ESP_LOGI(TAG, "依赖: esp-tflite-micro 或 esp-dl");
    ESP_LOGI(TAG, "==================================");

    /* TODO: 模型加载代码（模型文件就绪后取消注释）
     *
     * s_tensor_arena = (uint8_t *)heap_caps_malloc(
     *     TENSOR_ARENA_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
     * if (!s_tensor_arena) {
     *     ESP_LOGE(TAG, "PSRAM 分配失败");
     *     return -1;
     * }
     *
     * const tflite::Model *model = tflite::GetModel(yolo_model_data);
     * if (model->version() != TFLITE_SCHEMA_VERSION) {
     *     ESP_LOGE(TAG, "模型版本不匹配");
     *     return -1;
     * }
     *
     * static tflite::AllOpsResolver resolver;
     * s_interpreter = new tflite::MicroInterpreter(
     *     model, resolver, s_tensor_arena, TENSOR_ARENA_SIZE);
     * if (s_interpreter->AllocateTensors() != kTfLiteOk) {
     *     ESP_LOGE(TAG, "张量分配失败");
     *     return -1;
     * }
     * ESP_LOGI(TAG, "YOLO 模型加载成功");
     */

    return 0;  /* 返回0表示框架就绪，但实际模型未加载 */
}

/* ---- 图像预处理: JPEG → RGB → resize 到 192x192 ---- */
static int preprocess(const uint8_t *frame, size_t len,
                      int8_t *output, int out_w, int out_h)
{
    /* TODO: 使用 fmt2rgb888 解码 JPEG，然后缩放到 model 输入尺寸
     *
     * uint8_t *rgb = malloc(out_w * out_h * 3);
     * if (!rgb) return -1;
     * if (!fmt2rgb888(frame, len, PIXFORMAT_JPEG, rgb)) {
     *     free(rgb); return -1;
     * }
     *
     * // 缩放 + INT8 量化 (假设 scale=0.0039, zero_point=-128)
     * for (int i = 0; i < out_w * out_h * 3; i++) {
     *     output[i] = (int8_t)(rgb[i] / 0.0039f - 128);
     * }
     * free(rgb);
     */

    return -1;  /* 模型就绪后改为 return 0 */
}

/* ---- 后处理: 解析 YOLO 输出 → 非极大值抑制(NMS) ---- */
static void postprocess(float *raw_output, int grid_size,
                        yolo_result_t *out)
{
    /* TODO: 解析 YOLO 的 84×grid×grid 输出
     *   每个格子: [cx, cy, w, h, obj_conf, cls1_conf, cls2_conf, ...]
     *
     * 对每个格子:
     *   ① 阈值过滤（obj_conf * cls_conf > CONF_THRESHOLD）
     *   ② NMS 去除重叠框
     *   ③ 填充 yolo_result_t
     */
    out->count = 0;
}

/* ============================================================ */

int detector_run(const uint8_t *frame, size_t len, yolo_result_t *out)
{
    if (!frame || !out) return -1;

    /* 预处理 */
    int8_t *input_data = (int8_t *)heap_caps_malloc(
        MODEL_INPUT_W * MODEL_INPUT_H * 3, MALLOC_CAP_SPIRAM);
    if (!input_data) return -1;

    if (preprocess(frame, len, input_data,
                   MODEL_INPUT_W, MODEL_INPUT_H) != 0) {
        free(input_data);
        return -1;
    }

    /* TODO: 运行推理
     *
     * memcpy(s_interpreter->input(0)->data.int8, input_data,
     *        MODEL_INPUT_W * MODEL_INPUT_H * 3);
     * s_interpreter->Invoke();
     *
     * float *output = s_interpreter->output(0)->data.f;
     * postprocess(output, MODEL_INPUT_W / 8, out);
     */

    free(input_data);
    return -1;  /* 模型就绪后改为 return 0 */
}

int detector_pick_target(yolo_result_t *yolo, int target_id, det_result_t *det)
{
    if (!yolo || !det || yolo->count == 0) return -1;

    /* 找置信度最高的指定类别目标 */
    yolo_box_t *best = NULL;
    float best_score = 0;

    for (int i = 0; i < yolo->count; i++) {
        yolo_box_t *b = &yolo->boxes[i];
        if (b->class_id == target_id && b->score > best_score) {
            best = b;
            best_score = b->score;
        }
    }

    if (!best) return -1;

    /* 转为 det_result_t (输入尺寸 192x192 → 映射到 160x120) */
    det->cx = (int)(best->x * 160);
    det->cy = (int)(best->y * 120);
    det->area = (int)(best->w * best->h * 160 * 120);
    det->detected = 1;

    ESP_LOGD(TAG, "%s: score=%.2f pos=(%d,%d)",
             CLASS_NAMES[target_id], best_score, det->cx, det->cy);
    return 0;
}
