#pragma once

#include <algorithm>
#include <cmath>

#include "dsp/Effect.hpp"

namespace dsp {

/// Pre-fx noise gate for cable hum and idle buzz (Reverb-X style always-on gate).
///
/// High-pass → envelope → gain reduction when level stays below threshold.
/// Intended to sit early in the chain, before reverb or amp sims.
class HumSuppressorEffect : public Effect {
public:
    void setThresholdDecibels(float thresholdDb) {
        thresholdLinear_ = dbToLinear(std::clamp(thresholdDb, -80.0f, 0.0f));
    }
    float thresholdDecibels() const { return linearToDb(thresholdLinear_); }

    /// Attenuation when gated (dB). −80 ≈ silence.
    void setFloorDecibels(float floorDb) {
        floorLinear_ = dbToLinear(std::clamp(floorDb, -100.0f, 0.0f));
    }
    float floorDecibels() const { return linearToDb(floorLinear_); }

    void setAttackSeconds(float seconds) {
        attackSeconds_ = std::clamp(seconds, 0.0001f, 0.1f);
    }
    float attackSeconds() const { return attackSeconds_; }

    void setReleaseSeconds(float seconds) {
        releaseSeconds_ = std::clamp(seconds, 0.005f, 1.0f);
    }
    float releaseSeconds() const { return releaseSeconds_; }

    /// Hold below threshold before closing (reduces chatter on decay tails).
    void setHoldSeconds(float seconds) {
        holdSeconds_ = std::clamp(seconds, 0.0f, 0.25f);
    }
    float holdSeconds() const { return holdSeconds_; }

    /// High-pass cutoff (Hz). 0 disables the filter.
    void setHighpassHz(float hz) {
        highpassHz_ = std::max(0.0f, hz);
    }
    float highpassHz() const { return highpassHz_; }

protected:
    void onPrepare(const ProcessSpec& spec) override {
        updateCoefficients(static_cast<float>(spec.sampleRate));
        highpassState_.assign(static_cast<size_t>(std::max(1, spec.numChannels)), 0.0f);
    }

    void onReset() override {
        std::fill(highpassState_.begin(), highpassState_.end(), 0.0f);
        envelope_ = 0.0f;
        gateGain_ = 1.0f;
        holdCountdown_ = 0.0f;
    }

    void onProcess(AudioBuffer& buffer) override {
        if (buffer.empty()) {
            return;
        }

        const float sampleRate = static_cast<float>(spec_.sampleRate);
        if (sampleRate > 0.0f) {
            updateCoefficients(sampleRate);
        }

        const int numSamples = buffer.numSamples();
        const int numChannels = buffer.numChannels();

        for (int i = 0; i < numSamples; ++i) {
            float peak = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch) {
                float sample = buffer.sample(ch, i);
                if (highpassHz_ > 0.0f) {
                    float& hp = highpassState_[static_cast<size_t>(ch)];
                    hp += highpassCoef_ * (sample - hp);
                    sample -= hp;
                }
                peak = std::max(peak, std::abs(sample));
            }

            const float level = peak;
            if (level > envelope_) {
                envelope_ += envelopeAttackCoef_ * (level - envelope_);
            } else {
                envelope_ += envelopeReleaseCoef_ * (level - envelope_);
            }

            float targetGain = floorLinear_;
            if (envelope_ >= thresholdLinear_) {
                targetGain = 1.0f;
                holdCountdown_ = holdSeconds_;
            } else if (holdCountdown_ > 0.0f) {
                targetGain = 1.0f;
                holdCountdown_ -= 1.0f / sampleRate;
            }

            if (targetGain > gateGain_) {
                gateGain_ += gateAttackCoef_ * (targetGain - gateGain_);
            } else {
                gateGain_ += gateReleaseCoef_ * (targetGain - gateGain_);
            }

            for (int ch = 0; ch < numChannels; ++ch) {
                buffer.sample(ch, i) *= gateGain_;
            }
        }
    }

private:
    static float dbToLinear(float db) {
        return std::pow(10.0f, db / 20.0f);
    }

    static float linearToDb(float linear) {
        if (linear <= 0.0f) {
            return -100.0f;
        }
        return 20.0f * std::log10(linear);
    }

    static float coefFromTime(float seconds, float sampleRate) {
        if (seconds <= 0.0f) {
            return 1.0f;
        }
        return 1.0f - std::exp(-1.0f / (seconds * sampleRate));
    }

    void updateCoefficients(float sampleRate) {
        envelopeAttackCoef_ = coefFromTime(0.001f, sampleRate);
        envelopeReleaseCoef_ = coefFromTime(0.020f, sampleRate);
        gateAttackCoef_ = coefFromTime(attackSeconds_, sampleRate);
        gateReleaseCoef_ = coefFromTime(releaseSeconds_, sampleRate);

        if (highpassHz_ > 0.0f) {
            const float rc = 1.0f / (2.0f * 3.14159265f * highpassHz_);
            highpassCoef_ = rc / (rc + 1.0f / sampleRate);
        } else {
            highpassCoef_ = 0.0f;
        }
    }

    float thresholdLinear_ = dbToLinear(-48.0f);
    float floorLinear_ = dbToLinear(-80.0f);
    float attackSeconds_ = 0.002f;
    float releaseSeconds_ = 0.08f;
    float holdSeconds_ = 0.015f;
    float highpassHz_ = 90.0f;

    float envelopeAttackCoef_ = 0.0f;
    float envelopeReleaseCoef_ = 0.0f;
    float gateAttackCoef_ = 0.0f;
    float gateReleaseCoef_ = 0.0f;
    float highpassCoef_ = 0.0f;

    float envelope_ = 0.0f;
    float gateGain_ = 1.0f;
    float holdCountdown_ = 0.0f;

    std::vector<float> highpassState_;
};

}  // namespace dsp
