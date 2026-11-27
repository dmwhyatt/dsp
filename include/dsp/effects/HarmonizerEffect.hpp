#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "dsp/Effect.hpp"
#include "dsp/PitchShifter.hpp"

namespace dsp {

/// Phase 0: fixed major third (+4) and fifth (+7) above the dry signal.
class HarmonizerEffect : public Effect {
public:
    static constexpr int kThirdSemitones = 4;
    static constexpr int kFifthSemitones = 7;

    void setHarmonyLevel(float level) { harmonyLevel_ = clamp01(level); }
    float harmonyLevel() const { return harmonyLevel_; }

    void setDryLevel(float level) { dryLevel_ = clamp01(level); }
    float dryLevel() const { return dryLevel_; }

protected:
    void onPrepare(const ProcessSpec& spec) override {
        thirdVoice_.prepare(spec.sampleRate);
        fifthVoice_.prepare(spec.sampleRate);
        thirdVoice_.setSemitoneOffset(kThirdSemitones);
        fifthVoice_.setSemitoneOffset(kFifthSemitones);

        const float sampleRate = static_cast<float>(spec.sampleRate);
        const float rc = 1.0f / (2.0f * 3.14159265f * 180.0f);
        harmonyHighpassCoef_ = rc / (rc + 1.0f / sampleRate);
    }

    void onReset() override {
        thirdVoice_.reset();
        fifthVoice_.reset();
        harmonyHighpassState_ = 0.0f;
    }

    void onProcess(AudioBuffer& buffer) override {
        if (buffer.numChannels() < 1 || buffer.empty()) {
            return;
        }

        float* mono = buffer.channel(0);
        const int numSamples = buffer.numSamples();

        const float dryGain = dryLevel_;
        const float harmonyGain = harmonyLevel_;

        for (int i = 0; i < numSamples; ++i) {
            const float dry = mono[i];
            float third = thirdVoice_.processSample(dry);
            float fifth = fifthVoice_.processSample(dry);
            float harmony = (third + fifth) * 0.5f * harmonyGain;

            // Keep low end on the dry path so harmony does not comb-filter the body.
            harmonyHighpassState_ += harmonyHighpassCoef_ * (harmony - harmonyHighpassState_);
            harmony -= harmonyHighpassState_;

            mono[i] = dry * dryGain + harmony;
        }

        for (int ch = 1; ch < buffer.numChannels(); ++ch) {
            float* dest = buffer.channel(ch);
            for (int i = 0; i < numSamples; ++i) {
                dest[i] = mono[i];
            }
        }
    }

private:
    static float clamp01(float value) {
        return std::clamp(value, 0.0f, 1.0f);
    }

    GrainPitchShifter thirdVoice_;
    GrainPitchShifter fifthVoice_;
    float harmonyLevel_ = 0.5f;
    float dryLevel_ = 0.5f;
    float harmonyHighpassCoef_ = 0.0f;
    float harmonyHighpassState_ = 0.0f;
};

}  // namespace dsp
