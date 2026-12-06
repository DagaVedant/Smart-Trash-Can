#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <string>
#include <vector>

#include "sortlogic.hpp"

using namespace sortlogic;

#define CHECK(x)                                              \
    do {                                                      \
        if (!(x)) {                                           \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); \
            std::exit(1);                                     \
        }                                                     \
    } while (0)

static bool near(float a, float b, float tolerance = 1e-4f) { return std::fabs(a - b) <= tolerance; }

static Scores only(WasteClass c, float p) {
    Scores s{};
    s.fill((1.0f - p) / (kClassCount - 1));
    s[static_cast<std::size_t>(c)] = p;
    return s;
}

struct Fake : Hardware {
    std::deque<float> weights;
    float last = 0.0f;
    float residual = 0.0f;
    Scores scores = only(WasteClass::metal, 0.9f);
    bool camera_ok = true;
    std::vector<Bin> tilts;
    int tares = 0;
    int holds = 0;
    int levels = 0;
    std::int64_t clock = 0;

    bool read_grams(float& grams) override {
        clock += 50;
        if (!weights.empty()) {
            last = weights.front();
            weights.pop_front();
        }
        grams = last;
        return true;
    }
    bool classify(Scores& out) override {
        out = scores;
        return camera_ok;
    }
    void tilt(Bin destination) override {
        tilts.push_back(destination);
        last = residual;
    }
    void hold_at_trash() override { ++holds; }
    void level() override { ++levels; }
    void tare() override { ++tares; }
    void delay_ms(int ms) override { clock += ms; }
    std::int64_t now_ms() override { return clock; }
};

static void test_mapping_matches_config() {
    std::ifstream file(JURISDICTION_YAML);
    CHECK(file.good());
    std::string line;
    int found = 0;
    bool threshold = false;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("confidence_threshold:", 0) == 0)
            threshold = near(std::stof(line.substr(line.find(':') + 1)), kConfidenceThreshold);
        for (const ClassInfo& c : kClasses) {
            const std::string key = std::string("  ") + c.name + ": ";
            if (line.rfind(key, 0) != 0) continue;
            CHECK(line.substr(key.size()) == (c.bin == Bin::recycle ? "recycle" : "trash"));
            ++found;
        }
    }
    CHECK(threshold);
    CHECK(found == static_cast<int>(kClassCount));
}

static void test_scores() {
    const std::int8_t logits[kClassCount] = {0, 0, 0, 32, 0, 0, 0};
    const Scores s = softmax(logits, -4);
    float total = 0.0f;
    for (float v : s) total += v;
    CHECK(near(total, 1.0f));
    CHECK(near(s[3], std::exp(2.0f) / (std::exp(2.0f) + 6.0f)));
    Scores even{};
    even.fill(1.0f / kClassCount);
    const Scores heavy = fuse_weight(even, 900.0f);
    CHECK(heavy[static_cast<std::size_t>(WasteClass::cardboard_paper)] < even[0]);
    CHECK(heavy[static_cast<std::size_t>(WasteClass::glass)] > even[0]);
}

static void test_gate() {
    CHECK(decide(only(WasteClass::metal, 0.9f)).bin == Bin::recycle);
    const Decision low = decide(only(WasteClass::metal, 0.3f));
    CHECK(low.bin == Bin::trash && low.gated);
    CHECK(decide(only(WasteClass::ewaste_hazard, 0.9f)).bin == Bin::trash);
}

static void test_calibration() {
    CHECK(near(to_grams({1000.0f, 0.5f}, 1200.0f), 100.0f));
    ServoCalibration servo;
    CHECK(near(angle_to_us(servo, 30.0f), 1833.0f, 0.01f));
    servo.invert = true;
    CHECK(near(angle_to_us(servo, 30.0f), 1167.0f, 0.01f));
    CHECK(near(angle_to_us(servo, 500.0f), kServoMinUs));
    CHECK(near(ease(0.0f), 0.0f) && near(ease(0.5f), 0.5f) && near(ease(1.0f), 1.0f));
    std::int32_t values[] = {9, 1, 5, 7, 3};
    CHECK(median(values, 5) == 5);
}

static void test_sorter() {
    Report report{};
    {
        Fake hw;
        Sorter sorter(hw, {});
        CHECK(!sorter.poll(report));
        hw.weights = {30.0f, 60.0f, 61.0f};
        CHECK(sorter.poll(report));
        CHECK(report.outcome == Outcome::sorted && near(report.grams, 61.0f));
        CHECK(hw.tilts == std::vector<Bin>{Bin::recycle} && hw.tares == 1);
    }
    {
        Fake hw;
        hw.scores = only(WasteClass::no_object, 0.95f);
        hw.weights = {20.0f, 20.0f};
        Sorter sorter(hw, {});
        CHECK(sorter.poll(report) && report.outcome == Outcome::nothing && hw.tilts.empty());
    }
    {
        Fake hw;
        hw.camera_ok = false;
        hw.weights = {20.0f, 20.0f};
        Sorter sorter(hw, {});
        CHECK(sorter.poll(report) && report.outcome == Outcome::failed);
        CHECK(hw.tilts == std::vector<Bin>{Bin::trash});
    }
    {
        Fake hw;
        hw.residual = 120.0f;
        hw.weights = {120.0f, 120.0f};
        Sorter sorter(hw, {});
        CHECK(sorter.poll(report) && report.outcome == Outcome::jammed);
        CHECK(hw.tilts.size() == 3 && hw.holds == 1 && hw.tares == 0);
        CHECK(!sorter.poll(report) && hw.tilts.size() == 3);
        hw.last = 0.0f;
        CHECK(!sorter.poll(report) && !sorter.jammed());
        CHECK(hw.levels == 1 && hw.tares == 1);
    }
}

static void test_prepare_input() {
    constexpr int w = 8, h = 6, size = 4;
    std::vector<std::uint8_t> frame(w * h * 2);
    for (int i = 0; i < w * h; ++i) {
        frame[2 * i] = 0xF8;
        frame[2 * i + 1] = 0x00;
    }
    std::vector<std::int8_t> out(size * size * 3);
    prepare_input(frame.data(), w, h, size, -7, out.data());
    for (int i = 0; i < size * size; ++i)
        CHECK(out[3 * i] == 127 && out[3 * i + 1] == -128 && out[3 * i + 2] == -128);

    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const bool white = x >= w / 2;
            frame[2 * (y * w + x)] = frame[2 * (y * w + x) + 1] = white ? 0xFF : 0x00;
        }
    prepare_input(frame.data(), w, h, size, -7, out.data());
    CHECK(out[0] == -128 && out[3 * 3] == 127);
    CHECK(out[3 * 1] < out[3 * 2]);
}

int main() {
    test_mapping_matches_config();
    test_scores();
    test_gate();
    test_calibration();
    test_sorter();
    test_prepare_input();
    std::puts("ok");
    return 0;
}
