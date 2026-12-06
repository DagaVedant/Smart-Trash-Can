#pragma once

class Scale {
public:
    void begin();
    bool read_counts(float& counts);
    void power_down();

private:
    bool read_raw(long& value);
    bool powered_ = false;
};
