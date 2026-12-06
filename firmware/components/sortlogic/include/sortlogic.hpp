#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace sortlogic {

constexpr std::size_t kClassCount = 7;

enum class WasteClass : std::uint8_t {
    rigid_plastic,
    soft_plastic_foam,
    cardboard_paper,
    metal,
    glass,
    ewaste_hazard,
    no_object,
};

enum class Bin : std::uint8_t { trash, recycle };

struct ClassInfo {
    const char* name;
    Bin bin;
    float min_grams;
    float max_grams;
};

constexpr float kNoLimit = 1e12f;
constexpr float kConfidenceThreshold = 0.5f;
constexpr float kOutOfRangeFactor = 0.25f;

constexpr std::array<ClassInfo, kClassCount> kClasses{{
    {"rigid_plastic", Bin::recycle, 5.0f, 700.0f},
    {"soft_plastic_foam", Bin::trash, 1.0f, 300.0f},
    {"cardboard_paper", Bin::recycle, 1.0f, 400.0f},
    {"metal", Bin::recycle, 8.0f, 600.0f},
    {"glass", Bin::recycle, 30.0f, 1500.0f},
    {"ewaste_hazard", Bin::trash, 5.0f, 1500.0f},
    {"no_object", Bin::trash, 0.0f, kNoLimit},
}};

using Scores = std::array<float, kClassCount>;

const ClassInfo& info(WasteClass c);
Scores softmax(const std::int8_t* logits, int exponent);
Scores fuse_weight(const Scores& probabilities, float grams);

struct Decision {
    WasteClass waste_class;
    float confidence;
    Bin bin;
    bool gated;
};

Decision decide(const Scores& probabilities);

struct ScaleCalibration {
    float offset = 0.0f;
    float grams_per_count = 1.0f / 420.0f;
};

float to_grams(const ScaleCalibration& c, float counts);

struct ServoCalibration {
    float center_us = 1500.0f;
    float us_per_deg = 11.1f;
    bool invert = false;
};

constexpr float kServoMinUs = 600.0f;
constexpr float kServoMaxUs = 2400.0f;

float angle_to_us(const ServoCalibration& c, float degrees);
float ease(float t);
std::int32_t median(std::int32_t* values, std::size_t count);

struct Settings {
    float tilt_angle_deg = 45.0f;
    int settle_ms = 400;
    int jam_retries = 2;
    float jam_residual_g = 5.0f;
    float threshold_g = 8.0f;
    float settle_tolerance_g = 2.0f;
    int settle_timeout_ms = 4000;
};

class Hardware {
public:
    virtual ~Hardware() = default;
    virtual bool read_grams(float& grams) = 0;
    virtual bool classify(Scores& probabilities) = 0;
    virtual void tilt(Bin destination) = 0;
    virtual void hold_at_trash() = 0;
    virtual void level() = 0;
    virtual void tare() = 0;
    virtual void delay_ms(int ms) = 0;
    virtual std::int64_t now_ms() = 0;
};

enum class Outcome : std::uint8_t { sorted, nothing, jammed, failed };

struct Report {
    Outcome outcome;
    Decision decision;
    float grams;
};

class Sorter {
public:
    Sorter(Hardware& hardware, const Settings& settings) : hw_(hardware), settings_(settings) {}
    bool poll(Report& report);
    bool jammed() const { return jammed_; }

private:
    float settled(float first);
    bool actuate(Bin destination);
    Report handle(float grams);

    Hardware& hw_;
    Settings settings_;
    bool jammed_ = false;
};

void prepare_input(const std::uint8_t* rgb565, int width, int height, int size, int exponent, std::int8_t* out);

}
