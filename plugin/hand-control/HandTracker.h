#pragma once

#include <atomic>
#include <memory>
#include <vector>

#include <juce_graphics/juce_graphics.h>

enum class HandGesture
{
    none,
    openPalm,
    fist
};

inline const char* toString(HandGesture gesture)
{
    switch (gesture)
    {
        case HandGesture::openPalm:
            return "Open";
        case HandGesture::fist:
            return "Fist";
        case HandGesture::none:
        default:
            return "None";
    }
}

struct HandObservation
{
    float x = 0.5f; // mirrored: 0 = left of selfie view, 1 = right
    float y = 0.5f; // 0 = bottom of frame, 1 = top
    float confidence = 0.0f;
    HandGesture gesture = HandGesture::none;
};

class HandTracker
{
public:
    HandTracker();
    ~HandTracker();

    HandTracker(const HandTracker&) = delete;
    HandTracker& operator=(const HandTracker&) = delete;

    // Returns up to getMaximumHandCount() hands. With more than one, results are
    // sorted left to right (mirrored x) and gesture smoothing is kept per position.
    std::vector<HandObservation> detect(const juce::Image& frame);

    // Thread-safe; applied on the next detect() call.
    void setMaximumHandCount(int count) { maxHands_.store(count < 2 ? 1 : 2); }
    int getMaximumHandCount() const { return maxHands_.load(); }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    std::atomic<int> maxHands_{1};
};
