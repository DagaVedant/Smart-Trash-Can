#include <fcntl.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "pan.hpp"
#include "pins.hpp"
#include "scale.hpp"
#include "sortlogic.hpp"
#include "vision.hpp"

namespace {

using namespace sortlogic;

constexpr char kTag[] = "smartbin";
constexpr char kStore[] = "smartbin";
constexpr char kKey[] = "calibration";
constexpr int kSleepUs = 500000;
constexpr int kAwakeMs = 100;
constexpr int kSampleGapMs = 40;
constexpr int kTiltHoldMs = 800;
constexpr int kLevelHoldMs = 300;
constexpr float kTrashSign = -1.0f;
constexpr float kRecycleSign = 1.0f;
constexpr adc_channel_t kBatteryChannel = ADC_CHANNEL_0;
constexpr int kBatteryDivider = 2;

struct Calibration {
    ScaleCalibration scale;
    ServoCalibration servo;
};

class Battery {
public:
    void begin() {
        adc_oneshot_unit_init_cfg_t unit{};
        unit.unit_id = ADC_UNIT_1;
        ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit, &adc_));
        adc_oneshot_chan_cfg_t channel{};
        channel.atten = ADC_ATTEN_DB_12;
        channel.bitwidth = ADC_BITWIDTH_DEFAULT;
        ESP_ERROR_CHECK(adc_oneshot_config_channel(adc_, kBatteryChannel, &channel));
        adc_cali_curve_fitting_config_t cali{};
        cali.unit_id = ADC_UNIT_1;
        cali.chan = kBatteryChannel;
        cali.atten = ADC_ATTEN_DB_12;
        cali.bitwidth = ADC_BITWIDTH_DEFAULT;
        calibrated_ = adc_cali_create_scheme_curve_fitting(&cali, &cali_) == ESP_OK;
    }

    int millivolts() {
        int raw = 0;
        int mv = 0;
        if (!calibrated_ || adc_oneshot_read(adc_, kBatteryChannel, &raw) != ESP_OK ||
            adc_cali_raw_to_voltage(cali_, raw, &mv) != ESP_OK)
            return -1;
        return mv * kBatteryDivider;
    }

private:
    adc_oneshot_unit_handle_t adc_ = nullptr;
    adc_cali_handle_t cali_ = nullptr;
    bool calibrated_ = false;
};

class Device : public Hardware {
public:
    Scale scale;
    Pan pan;
    Vision vision;
    ScaleCalibration scale_calibration;
    Settings settings;

    bool read_grams(float& grams) override {
        vTaskDelay(pdMS_TO_TICKS(kSampleGapMs));
        float counts;
        if (!scale.read_counts(counts)) return false;
        grams = to_grams(scale_calibration, counts);
        return true;
    }

    bool classify(Scores& probabilities) override { return vision.classify(probabilities); }

    void tilt(Bin destination) override {
        pan.move((destination == Bin::recycle ? kRecycleSign : kTrashSign) * settings.tilt_angle_deg);
        vTaskDelay(pdMS_TO_TICKS(kTiltHoldMs));
        level();
    }

    void hold_at_trash() override {
        pan.move(kTrashSign * settings.tilt_angle_deg);
        pan.rest(kLevelHoldMs);
    }

    void level() override {
        pan.move(0.0f);
        pan.rest(kLevelHoldMs);
    }

    void tare() override {
        float counts;
        if (scale.read_counts(counts))
            scale_calibration.offset = counts;
        else
            ESP_LOGE(kTag, "tare failed, check the load cell");
    }

    void delay_ms(int ms) override { vTaskDelay(pdMS_TO_TICKS(ms)); }
    std::int64_t now_ms() override { return esp_timer_get_time() / 1000; }
};

Calibration load_calibration() {
    Calibration stored;
    nvs_handle_t handle;
    if (nvs_open(kStore, NVS_READONLY, &handle) != ESP_OK) return stored;
    Calibration read;
    std::size_t size = sizeof(read);
    if (nvs_get_blob(handle, kKey, &read, &size) == ESP_OK && size == sizeof(read)) stored = read;
    nvs_close(handle);
    return stored;
}

bool save_calibration(const Calibration& calibration) {
    nvs_handle_t handle;
    if (nvs_open(kStore, NVS_READWRITE, &handle) != ESP_OK) return false;
    const bool ok = nvs_set_blob(handle, kKey, &calibration, sizeof(calibration)) == ESP_OK &&
                    nvs_commit(handle) == ESP_OK;
    nvs_close(handle);
    return ok;
}

void run_command(Device& device, const char* line) {
    float value = 0.0f;
    if (std::strcmp(line, "tare") == 0) {
        device.tare();
    } else if (std::sscanf(line, "scale %f", &value) == 1) {
        float counts;
        if (value <= 0.0f || !device.scale.read_counts(counts) || counts == device.scale_calibration.offset) {
            std::printf("scale: tare empty, add a known weight, then scale <grams>\n");
            return;
        }
        device.scale_calibration.grams_per_count = value / (counts - device.scale_calibration.offset);
    } else if (std::sscanf(line, "centre %f", &value) == 1) {
        if (!(value >= kServoMinUs && value <= kServoMaxUs)) {
            std::printf("centre: %.0f to %.0f us\n", kServoMinUs, kServoMaxUs);
            return;
        }
        device.pan.calibration.center_us = value;
        device.level();
    } else if (std::strcmp(line, "invert") == 0) {
        device.pan.calibration.invert = !device.pan.calibration.invert;
    } else if (std::strcmp(line, "save") == 0) {
        std::printf(save_calibration({device.scale_calibration, device.pan.calibration}) ? "saved\n" : "save failed\n");
        return;
    } else {
        std::printf("commands: tare, scale <grams>, centre <us>, invert, save\n");
        return;
    }
    std::printf("ok\n");
}

void poll_console(Device& device) {
    static char line[48];
    static std::size_t length = 0;
    char c;
    while (read(STDIN_FILENO, &c, 1) == 1) {
        if (c != '\r' && c != '\n') {
            if (length < sizeof(line) - 1) line[length++] = c;
            continue;
        }
        if (!length) continue;
        line[length] = '\0';
        length = 0;
        run_command(device, line);
    }
}

void log_report(const Report& report, const Device& device, int battery_mv) {
    static const char* const outcomes[] = {"sorted", "nothing", "jammed", "failed"};
    ESP_LOGI(kTag, "%s: %s %.2f -> %s%s, %.1f g, %d ms, battery %d mV",
             outcomes[static_cast<int>(report.outcome)], info(report.decision.waste_class).name,
             report.decision.confidence, report.decision.bin == Bin::recycle ? "recycle" : "trash",
             report.decision.gated ? " (low confidence)" : "", report.grams, device.vision.last_inference_ms(),
             battery_mv);
}

}

extern "C" void app_main() {
    esp_err_t nvs = nvs_flash_init();
    if (nvs == ESP_ERR_NVS_NO_FREE_PAGES || nvs == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        nvs = nvs_flash_init();
    }
    ESP_ERROR_CHECK(nvs);
    fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK);

    static Device device;
    static Battery battery;
    const Calibration calibration = load_calibration();
    device.scale_calibration = calibration.scale;
    pins::output(pins::kLed, 0);
    gpio_reset_pin(pins::kUsbPowerGood);
    gpio_set_direction(pins::kUsbPowerGood, GPIO_MODE_INPUT);
    gpio_set_pull_mode(pins::kUsbPowerGood, GPIO_PULLUP_ONLY);
    battery.begin();
    device.scale.begin();
    device.pan.begin(calibration.servo);
    device.level();

    if (!device.vision.begin()) {
        while (true) {
            gpio_set_level(pins::kLed, !(esp_timer_get_time() / 100000 % 2));
            vTaskDelay(pdMS_TO_TICKS(50));
        }
    }
    device.tare();
    ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(kSleepUs));

    static Sorter sorter(device, device.settings);
    bool led = false;
    while (true) {
        poll_console(device);
        Report report;
        if (sorter.poll(report)) log_report(report, device, battery.millivolts());
        led = sorter.jammed() && !led;
        gpio_set_level(pins::kLed, led);
        if (gpio_get_level(pins::kUsbPowerGood) == 0) {
            vTaskDelay(pdMS_TO_TICKS(kAwakeMs));
        } else {
            device.scale.power_down();
            esp_light_sleep_start();
        }
    }
}
