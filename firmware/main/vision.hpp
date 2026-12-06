#pragma once

#include "dl_model_base.hpp"
#include "sortlogic.hpp"

class Vision {
public:
    bool begin();
    bool classify(sortlogic::Scores& probabilities);
    int last_inference_ms() const { return inference_ms_; }

private:
    bool capture();
    dl::Model* model_ = nullptr;
    int inference_ms_ = 0;
};
