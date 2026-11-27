#include "HandTracker.h"

struct HandTracker::Impl
{
};

HandTracker::HandTracker()
    : impl_(std::make_unique<Impl>()) {}

HandTracker::~HandTracker() = default;

std::vector<HandObservation> HandTracker::detect(const juce::Image&)
{
    return {};
}
