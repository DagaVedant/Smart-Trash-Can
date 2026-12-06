#include "sortlogic.hpp"

#include <algorithm>
#include <cmath>

namespace sortlogic {

const ClassInfo& info(WasteClass c) { return kClasses[static_cast<std::size_t>(c)]; }

Scores softmax(const std::int8_t* logits, int exponent) {
    const std::int8_t top = *std::max_element(logits, logits + kClassCount);
    Scores out{};
    float total = 0.0f;
    for (std::size_t i = 0; i < kClassCount; ++i) {
        out[i] = std::exp(std::ldexp(static_cast<float>(logits[i] - top), exponent));
        total += out[i];
    }
    for (float& v : out) v /= total;
    return out;
}

Scores fuse_weight(const Scores& probabilities, float grams) {
    Scores out = probabilities;
    float total = 0.0f;
    for (std::size_t i = 0; i < kClassCount; ++i) {
        if (!(grams >= kClasses[i].min_grams && grams <= kClasses[i].max_grams)) out[i] *= kOutOfRangeFactor;
        total += out[i];
    }
    if (total <= 0.0f) return probabilities;
    for (float& v : out) v /= total;
    return out;
}

Decision decide(const Scores& probabilities) {
    const auto best = std::max_element(probabilities.begin(), probabilities.end());
    const auto waste_class = static_cast<WasteClass>(best - probabilities.begin());
    const Bin mapped = info(waste_class).bin;
    if (*best < kConfidenceThreshold) return {waste_class, *best, Bin::trash, mapped == Bin::recycle};
    return {waste_class, *best, mapped, false};
}

float to_grams(const ScaleCalibration& c, float counts) { return (counts - c.offset) * c.grams_per_count; }

float angle_to_us(const ServoCalibration& c, float degrees) {
    const float sign = c.invert ? -1.0f : 1.0f;
    return std::clamp(c.center_us + sign * degrees * c.us_per_deg, kServoMinUs, kServoMaxUs);
}

float ease(float t) { return t * t * (3.0f - 2.0f * t); }

std::int32_t median(std::int32_t* values, std::size_t count) {
    std::sort(values, values + count);
    if (count % 2) return values[count / 2];
    return (values[count / 2 - 1] + values[count / 2]) / 2;
}

bool Sorter::poll(Report& report) {
    float grams = 0.0f;
    if (!hw_.read_grams(grams)) return false;
    if (jammed_) {
        if (grams < settings_.threshold_g) {
            jammed_ = false;
            hw_.level();
            hw_.delay_ms(settings_.settle_ms);
            hw_.tare();
        }
        return false;
    }
    if (grams < settings_.threshold_g) return false;
    report = handle(settled(grams));
    return true;
}

float Sorter::settled(float first) {
    const std::int64_t deadline = hw_.now_ms() + settings_.settle_timeout_ms;
    float previous = first;
    while (hw_.now_ms() < deadline) {
        float current = 0.0f;
        if (!hw_.read_grams(current)) break;
        if (std::fabs(current - previous) <= settings_.settle_tolerance_g) return current;
        previous = current;
    }
    return previous;
}

Report Sorter::handle(float grams) {
    hw_.delay_ms(settings_.settle_ms);
    Scores probabilities{};
    const bool seen = hw_.classify(probabilities);
    Decision decision{WasteClass::no_object, 0.0f, Bin::trash, false};
    if (seen) decision = decide(fuse_weight(probabilities, grams));
    if (seen && decision.waste_class == WasteClass::no_object && decision.confidence >= kConfidenceThreshold) {
        hw_.tare();
        return {Outcome::nothing, decision, grams};
    }
    if (!actuate(decision.bin)) {
        jammed_ = true;
        return {Outcome::jammed, decision, grams};
    }
    hw_.tare();
    return {seen ? Outcome::sorted : Outcome::failed, decision, grams};
}

bool Sorter::actuate(Bin destination) {
    for (int attempt = 0; attempt <= settings_.jam_retries; ++attempt) {
        hw_.tilt(destination);
        float left = 0.0f;
        if (hw_.read_grams(left) && left < settings_.jam_residual_g) return true;
    }
    hw_.hold_at_trash();
    return false;
}

void prepare_input(const std::uint8_t* rgb565, int width, int height, int size, int exponent, std::int8_t* out) {
    const int side = std::min(width, height);
    const int left = (width - side) / 2;
    const int top = (height - side) / 2;
    const float scale = static_cast<float>(side) / size;
    const float support = std::max(scale, 1.0f);

    std::int8_t quantized[256];
    for (int v = 0; v < 256; ++v) {
        const float q = std::nearbyint(std::ldexp(v / 127.5f - 1.0f, -exponent));
        quantized[v] = static_cast<std::int8_t>(std::clamp(q, -128.0f, 127.0f));
    }

    auto window = [&](int i, int& first, int& last, float& center) {
        center = (i + 0.5f) * scale;
        first = std::max(0, static_cast<int>(center - support));
        last = std::min(side - 1, static_cast<int>(center + support));
    };

    for (int y = 0; y < size; ++y) {
        int y0, y1;
        float cy;
        window(y, y0, y1, cy);
        for (int x = 0; x < size; ++x) {
            int x0, x1;
            float cx;
            window(x, x0, x1, cx);
            float sum[3] = {0.0f, 0.0f, 0.0f};
            float total = 0.0f;
            for (int sy = y0; sy <= y1; ++sy) {
                const float wy = std::max(0.0f, 1.0f - std::fabs(sy + 0.5f - cy) / support);
                for (int sx = x0; sx <= x1; ++sx) {
                    const float w = wy * std::max(0.0f, 1.0f - std::fabs(sx + 0.5f - cx) / support);
                    const std::uint8_t* p = rgb565 + 2 * ((top + sy) * width + left + sx);
                    const unsigned pixel = (p[0] << 8) | p[1];
                    const unsigned r = pixel >> 11, g = (pixel >> 5) & 63, b = pixel & 31;
                    sum[0] += w * ((r << 3) | (r >> 2));
                    sum[1] += w * ((g << 2) | (g >> 4));
                    sum[2] += w * ((b << 3) | (b >> 2));
                    total += w;
                }
            }
            for (int k = 0; k < 3; ++k) *out++ = quantized[static_cast<int>(sum[k] / total + 0.5f)];
        }
    }
}

}
