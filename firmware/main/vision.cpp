#include "vision.hpp"

#include <vector>

#include "esp_camera.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pins.hpp"

extern const std::uint8_t model_start[] asm("_binary_smartbin_espdl_start");

namespace {

constexpr char kTag[] = "vision";
constexpr int kInputSize = 160;
constexpr int kCameraPowerMs = 50;
constexpr int kDiscardFrames = 5;
constexpr int kXclkHz = 10000000;

camera_config_t camera_config() {
    camera_config_t c{};
    c.pin_pwdn = -1;
    c.pin_reset = -1;
    c.pin_xclk = pins::kCamXclk;
    c.pin_sccb_sda = pins::kCamSda;
    c.pin_sccb_scl = pins::kCamScl;
    c.pin_d7 = pins::kCamD7;
    c.pin_d6 = pins::kCamD6;
    c.pin_d5 = pins::kCamD5;
    c.pin_d4 = pins::kCamD4;
    c.pin_d3 = pins::kCamD3;
    c.pin_d2 = pins::kCamD2;
    c.pin_d1 = pins::kCamD1;
    c.pin_d0 = pins::kCamD0;
    c.pin_vsync = pins::kCamVsync;
    c.pin_href = pins::kCamHref;
    c.pin_pclk = pins::kCamPclk;
    c.xclk_freq_hz = kXclkHz;
    c.ledc_timer = LEDC_TIMER_0;
    c.ledc_channel = LEDC_CHANNEL_0;
    c.pixel_format = PIXFORMAT_RGB565;
    c.frame_size = FRAMESIZE_QVGA;
    c.fb_count = 1;
    c.fb_location = CAMERA_FB_IN_PSRAM;
    c.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    return c;
}

void log_heap(const char* when) {
    ESP_LOGI(kTag, "%s: free internal %u, free psram %u, lowest psram %u", when,
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)),
             static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)),
             static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_SPIRAM)));
}

}

bool Vision::begin() {
    pins::output(pins::kCamEnable, 0);
    pins::output(pins::kLight, 0);
    log_heap("before model");
    model_ = new dl::Model(reinterpret_cast<const char*>(model_start), fbs::MODEL_LOCATION_IN_FLASH_RODATA, 0,
                           dl::MEMORY_MANAGER_GREEDY, nullptr, false);
    log_heap("after model");
    if (!model_->is_built()) {
        ESP_LOGE(kTag, "model did not load");
        return false;
    }
    const dl::TensorBase* input = model_->get_input();
    const dl::TensorBase* output = model_->get_output();
    const std::vector<int> expected{1, kInputSize, kInputSize, 3};
    if (input->shape != expected || input->dtype != dl::DATA_TYPE_INT8 || output->dtype != dl::DATA_TYPE_INT8 ||
        output->size != static_cast<int>(sortlogic::kClassCount)) {
        ESP_LOGE(kTag, "model input or output does not match this firmware");
        return false;
    }
    model_->profile_memory();
    return true;
}

bool Vision::capture() {
    const camera_config_t config = camera_config();
    if (esp_camera_init(&config) != ESP_OK) return false;
    for (int i = 0; i < kDiscardFrames; ++i) {
        camera_fb_t* frame = esp_camera_fb_get();
        if (frame) esp_camera_fb_return(frame);
    }
    camera_fb_t* frame = esp_camera_fb_get();
    const bool ok = frame && frame->len >= frame->width * frame->height * 2;
    if (ok) {
        dl::TensorBase* input = model_->get_input();
        sortlogic::prepare_input(frame->buf, frame->width, frame->height, kInputSize, input->exponent,
                                 input->get_element_ptr<std::int8_t>());
    }
    if (frame) esp_camera_fb_return(frame);
    esp_camera_deinit();
    return ok;
}

bool Vision::classify(sortlogic::Scores& probabilities) {
    gpio_set_level(pins::kLight, 1);
    gpio_set_level(pins::kCamEnable, 1);
    vTaskDelay(pdMS_TO_TICKS(kCameraPowerMs));
    const bool seen = capture();
    gpio_set_level(pins::kCamEnable, 0);
    gpio_set_level(pins::kLight, 0);
    if (!seen) {
        ESP_LOGE(kTag, "no photo");
        return false;
    }
    const std::int64_t start = esp_timer_get_time();
    model_->run(dl::RUNTIME_MODE_MULTI_CORE);
    inference_ms_ = static_cast<int>((esp_timer_get_time() - start) / 1000);
    dl::TensorBase* output = model_->get_output();
    probabilities = sortlogic::softmax(output->get_element_ptr<std::int8_t>(), output->exponent);
    log_heap("after photo");
    return true;
}
