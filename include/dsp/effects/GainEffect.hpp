#pragma once

#include <cmath>

#include "dsp/Effect.hpp"

namespace dsp {

/// Unity-gain amplifier with linear or decibel control.
class GainEffect : public Effect {
public:
    GainEffect() = default;

    void setGainLinear(float gain) { gainLinear_ = gain; }
    float gainLinear() const { return gainLinear_; }

    void setGainDecibels(float gainDb) {
        gainLinear_ = decibelsToLinear(gainDb);
    }

    float gainDecibels() const { return linearToDecibels(gainLinear_); }

protected:
    void onPrepare(const ProcessSpec& /*spec*/) override {}

    void onReset() override {}

    void onProcess(AudioBuffer& buffer) override {
        const float gain = gainLinear_;
        for (int ch = 0; ch < buffer.numChannels(); ++ch) {
            float* samples = buffer.channel(ch);
            for (int i = 0; i < buffer.numSamples(); ++i) {
                samples[i] *= gain;
            }
        }
    }

private:
    static float decibelsToLinear(float gainDb) {
        return std::pow(10.0f, gainDb / 20.0f);
    }

    static float linearToDecibels(float gain) {
        if (gain <= 0.0f) {
            return -100.0f;
        }
        return 20.0f * std::log10(gain);
    }

    float gainLinear_ = 1.0f;
};

}  // namespace dsp
