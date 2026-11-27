#pragma once

namespace dsp {

/// Host configuration passed once before audio starts (and when it changes).
struct ProcessSpec {
    double sampleRate = 44100.0;
    int maxBlockSize = 512;
    int numChannels = 2;
};

}  // namespace dsp
