#pragma once

#include "driver/gpio.h"

namespace pins {

constexpr gpio_num_t kHxDout = GPIO_NUM_2;
constexpr gpio_num_t kHxSck = GPIO_NUM_4;
constexpr gpio_num_t kHxRate = GPIO_NUM_5;
constexpr gpio_num_t kServoPwm = GPIO_NUM_6;
constexpr gpio_num_t kServoEnable = GPIO_NUM_7;
constexpr gpio_num_t kUsbPowerGood = GPIO_NUM_8;
constexpr gpio_num_t kLed = GPIO_NUM_9;
constexpr gpio_num_t kCamEnable = GPIO_NUM_10;
constexpr int kCamD2 = 11;
constexpr int kCamD1 = 12;
constexpr int kCamD3 = 13;
constexpr int kCamD0 = 14;
constexpr int kCamD4 = 15;
constexpr int kCamPclk = 16;
constexpr int kCamD5 = 17;
constexpr int kCamD6 = 18;
constexpr int kCamXclk = 21;
constexpr int kCamHref = 33;
constexpr int kCamVsync = 34;
constexpr int kCamSda = 35;
constexpr gpio_num_t kLight = GPIO_NUM_38;
constexpr int kCamD7 = 47;
constexpr int kCamScl = 48;

inline void output(gpio_num_t pin, int level) {
    gpio_reset_pin(pin);
    gpio_set_level(pin, level);
    gpio_set_direction(pin, GPIO_MODE_OUTPUT);
    gpio_sleep_sel_dis(pin);
}

}
