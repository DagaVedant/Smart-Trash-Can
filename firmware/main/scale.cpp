#include "scale.hpp"

#include <cstdint>

#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pins.hpp"
#include "sortlogic.hpp"

namespace {

constexpr int kSamples = 5;
constexpr int kPowerUpMs = 60;
constexpr std::int64_t kReadyTimeoutUs = 200000;
portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

int pulse() {
    portENTER_CRITICAL(&lock);
    gpio_set_level(pins::kHxSck, 1);
    esp_rom_delay_us(1);
    const int bit = gpio_get_level(pins::kHxDout);
    gpio_set_level(pins::kHxSck, 0);
    portEXIT_CRITICAL(&lock);
    esp_rom_delay_us(1);
    return bit;
}

}

void Scale::begin() {
    gpio_reset_pin(pins::kHxDout);
    gpio_set_direction(pins::kHxDout, GPIO_MODE_INPUT);
    gpio_sleep_sel_dis(pins::kHxDout);
    pins::output(pins::kHxRate, 1);
    pins::output(pins::kHxSck, 1);
}

void Scale::power_down() {
    gpio_set_level(pins::kHxSck, 1);
    powered_ = false;
}

bool Scale::read_raw(long& value) {
    const std::int64_t deadline = esp_timer_get_time() + kReadyTimeoutUs;
    while (gpio_get_level(pins::kHxDout)) {
        if (esp_timer_get_time() > deadline) return false;
        vTaskDelay(1);
    }
    std::uint32_t bits = 0;
    for (int i = 0; i < 24; ++i) bits = (bits << 1) | pulse();
    pulse();
    value = static_cast<std::int32_t>(bits << 8) >> 8;
    return value != -1 && value != 0x7FFFFF && value != -0x800000;
}

bool Scale::read_counts(float& counts) {
    if (!powered_) {
        gpio_set_level(pins::kHxSck, 0);
        vTaskDelay(pdMS_TO_TICKS(kPowerUpMs));
        powered_ = true;
        long discard;
        read_raw(discard);
    }
    std::int32_t values[kSamples];
    int count = 0;
    for (int attempt = 0; attempt < 2 * kSamples && count < kSamples; ++attempt) {
        long value;
        if (read_raw(value)) values[count++] = value;
    }
    if (!count) return false;
    counts = static_cast<float>(sortlogic::median(values, count));
    return true;
}
