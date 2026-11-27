#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "dsp/Effect.hpp"

namespace dsp {

namespace detail {

class DelayLine {
public:
    void prepare(int delaySamples) {
        delaySamples_ = std::max(1, delaySamples);
        buffer_.assign(static_cast<size_t>(delaySamples_) + 1u, 0.0f);
        writePos_ = 0;
    }

    void reset() {
        std::fill(buffer_.begin(), buffer_.end(), 0.0f);
        writePos_ = 0;
    }

    float read() const {
        int readPos = writePos_ - delaySamples_;
        if (readPos < 0) {
            readPos += static_cast<int>(buffer_.size());
        }
        return buffer_[static_cast<size_t>(readPos)];
    }

    void write(float value) {
        buffer_[static_cast<size_t>(writePos_)] = value;
        writePos_ = (writePos_ + 1) % static_cast<int>(buffer_.size());
    }

private:
    std::vector<float> buffer_;
    int delaySamples_ = 1;
    int writePos_ = 0;
};

}  // namespace detail

/// Rainger Reverb-X style: dry always present; reverb blooms only when input
/// exceeds a threshold, then is hard-gated when level drops (sample-chop tails).
class GatedReverbEffect : public Effect {
public:
    void setMix(float mix) { mix_ = clamp01(mix); }
    float mix() const { return mix_; }

    /// Reverb decay time in seconds (roughly Size on Reverb-X).
    void setDecaySeconds(float seconds) {
        decaySeconds_ = std::clamp(seconds, 0.05f, 6.0f);
    }
    float decaySeconds() const { return decaySeconds_; }

    /// Gate opens when envelope exceeds this level (linear 0–1).
    void setThresholdLinear(float threshold) {
        thresholdLinear_ = std::clamp(threshold, 0.0001f, 1.0f);
    }
    float thresholdLinear() const { return thresholdLinear_; }

    void setThresholdDecibels(float thresholdDb) {
        setThresholdLinear(std::pow(10.0f, thresholdDb / 20.0f));
    }

    /// Post-reverb saturation (Reverb-X distortion after the tank).
    void setDrive(float drive) { drive_ = std::max(0.0f, drive); }
    float drive() const { return drive_; }

    /// How fast the gate closes when level drops (seconds). Lower = harder chop.
    void setGateReleaseSeconds(float seconds) {
        gateReleaseSeconds_ = std::clamp(seconds, 0.001f, 0.5f);
    }
    float gateReleaseSeconds() const { return gateReleaseSeconds_; }

    /// Darker reverb tone (low-pass in feedback), 0 bright – 1 dark.
    void setTone(float tone) { tone_ = clamp01(tone); }
    float tone() const { return tone_; }

private:
    struct CombFilter {
        detail::DelayLine line;
        float lpState = 0.0f;
    };

protected:
    void onPrepare(const ProcessSpec& spec) override {
        const float sampleRate = static_cast<float>(spec.sampleRate);
        const float scale = sampleRate / 44100.0f;

        const std::vector<int> combDelaySamples = {
            static_cast<int>(1116.0f * scale),
            static_cast<int>(1188.0f * scale),
            static_cast<int>(1277.0f * scale),
            static_cast<int>(1422.0f * scale),
        };
        const std::vector<int> allpassDelaySamples = {
            static_cast<int>(556.0f * scale),
            static_cast<int>(225.0f * scale),
        };

        combFilters_.resize(combDelaySamples.size());
        for (size_t i = 0; i < combFilters_.size(); ++i) {
            combFilters_[i].line.prepare(combDelaySamples[i]);
            combFilters_[i].lpState = 0.0f;
        }

        allpassFilters_.resize(allpassDelaySamples.size());
        for (size_t i = 0; i < allpassFilters_.size(); ++i) {
            allpassFilters_[i].prepare(allpassDelaySamples[i]);
        }

        updateCoefficients(sampleRate);
    }

    void onReset() override {
        for (auto& comb : combFilters_) {
            comb.line.reset();
            comb.lpState = 0.0f;
        }
        for (auto& ap : allpassFilters_) {
            ap.reset();
        }
        envelope_ = 0.0f;
        gateGain_ = 0.0f;
    }

    void onProcess(AudioBuffer& buffer) override {
        if (buffer.empty()) {
            return;
        }

        const float sampleRate = static_cast<float>(spec_.sampleRate);
        if (sampleRate > 0.0f) {
            gateReleaseCoef_ = coefFromTime(gateReleaseSeconds_, sampleRate);
        }
        updateFeedback();

        const int numSamples = buffer.numSamples();
        const int numChannels = buffer.numChannels();

        for (int i = 0; i < numSamples; ++i) {
            float dryMono = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch) {
                dryMono += buffer.sample(ch, i);
            }
            dryMono /= static_cast<float>(std::max(1, numChannels));

            const float level = std::abs(dryMono);
            if (level > envelope_) {
                envelope_ += envelopeAttackCoef_ * (level - envelope_);
            } else {
                envelope_ += envelopeReleaseCoef_ * (level - envelope_);
            }

            const float targetGate =
                envelope_ >= thresholdLinear_ ? 1.0f : 0.0f;
            if (targetGate > gateGain_) {
                gateGain_ += gateAttackCoef_ * (targetGate - gateGain_);
            } else {
                gateGain_ += gateReleaseCoef_ * (targetGate - gateGain_);
            }

            float wet = processReverbSample(dryMono);
            wet = saturate(wet, drive_);
            wet *= gateGain_;

            const float wetGain = mix_;
            for (int ch = 0; ch < numChannels; ++ch) {
                buffer.sample(ch, i) += wet * wetGain;
            }
        }
    }

private:
    static float clamp01(float value) {
        return std::clamp(value, 0.0f, 1.0f);
    }

    void updateCoefficients(float sampleRate) {
        envelopeAttackCoef_ = coefFromTime(0.003f, sampleRate);
        envelopeReleaseCoef_ = coefFromTime(0.050f, sampleRate);
        gateAttackCoef_ = coefFromTime(0.008f, sampleRate);
        gateReleaseCoef_ = coefFromTime(gateReleaseSeconds_, sampleRate);
    }

    static float coefFromTime(float seconds, float sampleRate) {
        if (seconds <= 0.0f) {
            return 1.0f;
        }
        return 1.0f - std::exp(-1.0f / (seconds * sampleRate));
    }

    void updateFeedback() {
        const float decay = std::clamp(decaySeconds_, 0.05f, 6.0f);
        const float room = 0.28f + 0.62f * std::exp(-decay / 2.5f);
        combFeedback_ = std::clamp(room, 0.2f, 0.92f);
        combDamping_ = 0.15f + 0.75f * tone_;
        allpassFeedback_ = 0.5f;
    }

    float processComb(float input, CombFilter& comb) {
        const float delayed = comb.line.read();
        comb.lpState = delayed * (1.0f - combDamping_) + comb.lpState * combDamping_;
        comb.line.write(input + combFeedback_ * comb.lpState);
        return delayed;
    }

    float processAllpass(float input, detail::DelayLine& line) {
        const float delayed = line.read();
        const float g = allpassFeedback_;
        const float output = -input + delayed;
        line.write(input + delayed * g);
        return output;
    }

    float processReverbSample(float input) {
        float sum = 0.0f;
        for (auto& comb : combFilters_) {
            sum += processComb(input, comb);
        }
        sum *= 0.25f;

        for (auto& line : allpassFilters_) {
            sum = processAllpass(sum, line);
        }
        return sum;
    }

    static float saturate(float sample, float drive) {
        if (drive <= 0.0f) {
            return sample;
        }
        const float gain = 1.0f + drive * 4.0f;
        return std::tanh(sample * gain) / std::tanh(gain);
    }

    float mix_ = 0.22f;
    float decaySeconds_ = 2.5f;
    float thresholdLinear_ = 0.05f;
    float drive_ = 0.35f;
    float gateReleaseSeconds_ = 0.012f;
    float tone_ = 0.55f;

    float combFeedback_ = 0.78f;
    float combDamping_ = 0.55f;
    float allpassFeedback_ = 0.5f;

    float envelopeAttackCoef_ = 0.0f;
    float envelopeReleaseCoef_ = 0.0f;
    float gateAttackCoef_ = 0.0f;
    float gateReleaseCoef_ = 0.0f;

    float envelope_ = 0.0f;
    float gateGain_ = 0.0f;

    std::vector<CombFilter> combFilters_;
    std::vector<detail::DelayLine> allpassFilters_;
};

}  // namespace dsp
