#pragma once

namespace dsp {

/// Non-owning view of interleaved-channel audio memory (planar layout).
///
/// channelData[c][n] is sample n on channel c. The host or wrapper owns the
/// backing storage; effects read and write through this view in place.
class AudioBuffer {
public:
    AudioBuffer() = default;

    AudioBuffer(float* const* channelData, int numChannels, int numSamples)
        : channelData_(channelData)
        , numChannels_(numChannels)
        , numSamples_(numSamples) {}

    float* const* channelData() const { return channelData_; }
    int numChannels() const { return numChannels_; }
    int numSamples() const { return numSamples_; }

    float* channel(int index) const { return channelData_[index]; }

    float& sample(int channel, int index) const {
        return channelData_[channel][index];
    }

    bool empty() const { return numSamples_ == 0 || numChannels_ == 0; }

private:
    float* const* channelData_ = nullptr;
    int numChannels_ = 0;
    int numSamples_ = 0;
};

}  // namespace dsp
