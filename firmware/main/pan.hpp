#pragma once

#include "sortlogic.hpp"

class Pan {
public:
    void begin(const sortlogic::ServoCalibration& calibration);
    void move(float degrees);
    void rest(int hold_ms);

    sortlogic::ServoCalibration calibration;

private:
    void pulse_us(float us);
    void power_up();
    float current_us_ = 1500.0f;
    bool powered_ = false;
};
