#include "pan.hpp"

#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pins.hpp"

namespace {

constexpr ledc_mode_t kMode = LEDC_LOW_SPEED_MODE;
constexpr ledc_channel_t kChannel = LEDC_CHANNEL_1;
constexpr int kPeriodUs = 20000;
constexpr int kDutySteps = 1 << 14;
constexpr int kSweepMs = 600;
constexpr int kStepMs = 20;
constexpr int kBoostStartMs = 20;

}

void Pan::begin(const sortlogic::ServoCalibration& initial) {
    calibration = initial;
    current_us_ = initial.center_us;
    pins::output(pins::kServoEnable, 0);

    ledc_timer_config_t timer{};
    timer.speed_mode = kMode;
    timer.duty_resolution = LEDC_TIMER_14_BIT;
    timer.timer_num = LEDC_TIMER_1;
    timer.freq_hz = 1000000 / kPeriodUs;
    timer.clk_cfg = LEDC_USE_APB_CLK;
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    ledc_channel_config_t channel{};
    channel.gpio_num = pins::kServoPwm;
    channel.speed_mode = kMode;
    channel.channel = kChannel;
    channel.timer_sel = LEDC_TIMER_1;
    ESP_ERROR_CHECK(ledc_channel_config(&channel));
    ESP_ERROR_CHECK(ledc_stop(kMode, kChannel, 0));
    gpio_sleep_sel_dis(pins::kServoPwm);
}

void Pan::pulse_us(float us) {
    ledc_set_duty(kMode, kChannel, static_cast<uint32_t>(us * kDutySteps / kPeriodUs));
    ledc_update_duty(kMode, kChannel);
    current_us_ = us;
}

void Pan::power_up() {
    if (powered_) return;
    gpio_set_level(pins::kServoEnable, 1);
    vTaskDelay(pdMS_TO_TICKS(kBoostStartMs));
    powered_ = true;
}

void Pan::move(float degrees) {
    power_up();
    const float start = current_us_;
    const float end = sortlogic::angle_to_us(calibration, degrees);
    constexpr int steps = kSweepMs / kStepMs;
    for (int step = 1; step <= steps; ++step) {
        pulse_us(start + (end - start) * sortlogic::ease(static_cast<float>(step) / steps));
        vTaskDelay(pdMS_TO_TICKS(kStepMs));
    }
}

void Pan::rest(int hold_ms) {
    vTaskDelay(pdMS_TO_TICKS(hold_ms));
    ledc_stop(kMode, kChannel, 0);
    gpio_set_level(pins::kServoEnable, 0);
    powered_ = false;
}
