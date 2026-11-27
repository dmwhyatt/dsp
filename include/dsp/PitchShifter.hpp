#pragma once

#include <cmath>
#include <cstdint>
#include <vector>

namespace dsp {

/// Grain playback at variable speed — produces a clear pitch shift (clicks at grain
/// boundaries; overlap-add can be added later). pitchRatio > 1 = higher pitch.
class GrainPitchShifter {
public:
    void prepare(double sampleRate) {
        grainSize_ = std::max(512, static_cast<int>(sampleRate * 0.04));
        grain_.assign(static_cast<size_t>(grainSize_), 0.0f);
        history_.assign(static_cast<size_t>(grainSize_ * 2), 0.0f);
        reset();
    }

    void reset() {
        historyWrite_ = 0;
        readPosition_ = 0.0f;
        primed_ = false;
    }

    void setSemitoneOffset(int semitones) {
        pitchRatio_ = std::pow(2.0f, static_cast<float>(semitones) / 12.0f);
    }

    float processSample(float input) {
        if (grain_.empty()) {
            return 0.0f;
        }

        const int historyLength = static_cast<int>(history_.size());
        history_[static_cast<size_t>(historyWrite_ % historyLength)] = input;
        ++historyWrite_;

        if (!primed_) {
            if (historyWrite_ < static_cast<std::int64_t>(grainSize_)) {
                return 0.0f;
            }
            captureGrain();
            primed_ = true;
            readPosition_ = 0.0f;
        }

        const float output = interpolateGrain(readPosition_);
        readPosition_ += pitchRatio_;

        if (readPosition_ >= static_cast<float>(grainSize_ - 2)) {
            captureGrain();
            readPosition_ = 0.0f;
        }

        return output;
    }

private:
    void captureGrain() {
        const int historyLength = static_cast<int>(history_.size());
        for (int i = 0; i < grainSize_; ++i) {
            const std::int64_t sampleIndex = historyWrite_ - grainSize_ + i;
            grain_[static_cast<size_t>(i)] =
                history_[static_cast<size_t>(sampleIndex % historyLength)];
        }
    }

    float interpolateGrain(float position) const {
        const int lastIndex = grainSize_ - 1;
        if (position >= static_cast<float>(lastIndex)) {
            return grain_[static_cast<size_t>(lastIndex)];
        }

        const int index0 = static_cast<int>(position);
        const int index1 = index0 + 1;
        const float fraction = position - static_cast<float>(index0);
        return grain_[static_cast<size_t>(index0)] * (1.0f - fraction) +
               grain_[static_cast<size_t>(index1)] * fraction;
    }

    std::vector<float> grain_;
    std::vector<float> history_;
    std::int64_t historyWrite_ = 0;
    float readPosition_ = 0.0f;
    float pitchRatio_ = 1.0f;
    int grainSize_ = 0;
    bool primed_ = false;
};

}  // namespace dsp
