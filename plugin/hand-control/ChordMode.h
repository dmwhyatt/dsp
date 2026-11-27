#pragma once

#include <array>
#include <cmath>
#include <vector>

#include <juce_core/juce_core.h>

// Chord mode: the left part of the range box holds a 12-segment pitch class
// wheel (C at the top, chromatic, clockwise) and the right part a vertical
// strip of chord qualities. The wheel side gets most of the width, since a
// circle needs it and the strip doesn't. Coordinates are the tracker's normalised hand
// space: x 0..1 left to right (mirrored selfie view), y 0..1 bottom to top.
namespace chord
{
constexpr int kNumRoots = 12;
constexpr int kNumQualities = 4;
constexpr int kMinOctave = 1;
constexpr int kMaxOctave = 5;
constexpr int kDefaultOctave = 3; // Ableton naming: C3 = MIDI 60

struct Quality
{
    const char* name;
    const char* symbol;
    std::array<int, 4> intervals;
    int count;
};

// Top to bottom in the strip.
inline const Quality& quality(int index)
{
    static const std::array<Quality, kNumQualities> qualities{{
        {"maj", "", {0, 4, 7, 0}, 3},
        {"min", "m", {0, 3, 7, 0}, 3},
        {"7", "7", {0, 4, 7, 10}, 4},
        {"dim", "dim", {0, 3, 6, 0}, 3},
    }};
    return qualities[static_cast<size_t>(juce::jlimit(0, kNumQualities - 1, index))];
}

inline const char* rootName(int pitchClass)
{
    static constexpr const char* names[kNumRoots] = {
        "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
    return pitchClass >= 0 && pitchClass < kNumRoots ? names[pitchClass] : "-";
}

inline juce::String chordName(int root, int qualityIndex)
{
    if (root < 0 || qualityIndex < 0)
        return "-";

    return juce::String(rootName(root)) + quality(qualityIndex).symbol;
}

// Close voicing, root position, root in the given octave.
inline std::vector<int> notes(int root, int qualityIndex, int octave)
{
    std::vector<int> result;
    if (root < 0 || qualityIndex < 0)
        return result;

    const int base = 60 + 12 * (juce::jlimit(kMinOctave, kMaxOctave, octave) - 3) + root;
    const auto& q = quality(qualityIndex);
    for (int i = 0; i < q.count; ++i)
        result.push_back(base + q.intervals[static_cast<size_t>(i)]);

    return result;
}

// Lengths along x are in x units; y distances are scaled by aspect
// (frame height / width) so the wheel is a true circle on screen.
struct Layout
{
    float aspect = 0.75f;
    float splitX = 0.5f; // hands left of this drive the wheel, right of it the strip
    float wheelX = 0.25f;
    float wheelY = 0.5f;
    float wheelRadius = 0.1f;
    float hubRadius = 0.03f;
    float stripLeft = 0.55f;
    float stripRight = 0.85f;
    float stripBottom = 0.15f;
    float stripTop = 0.85f;
};

constexpr float kMaxWheelShare = 0.62f; // of the range box width
constexpr float kMinWheelShare = 0.50f;
constexpr float kWheelFill = 0.49f;     // radius as a fraction of the wheel area's smaller side
constexpr float kHubShare = 0.22f;      // silent centre, as a fraction of the radius

inline Layout makeLayout(float rangeSize, float aspect)
{
    const float size = juce::jlimit(0.40f, 0.90f, rangeSize);
    const float inset = 0.5f * (1.0f - size);

    Layout layout;
    layout.aspect = aspect > 1.0e-4f ? aspect : 0.75f;

    // Wide frames are height-limited: give the wheel only the width it can use.
    const float boxHeight = size * layout.aspect; // in x units
    const float wheelWidth = juce::jlimit(kMinWheelShare * size, kMaxWheelShare * size, boxHeight);
    layout.splitX = inset + wheelWidth;

    layout.wheelX = inset + 0.5f * wheelWidth;
    layout.wheelY = 0.5f;
    layout.wheelRadius = kWheelFill * juce::jmin(wheelWidth, boxHeight);
    layout.hubRadius = kHubShare * layout.wheelRadius;

    const float pad = 0.04f * size;
    layout.stripLeft = layout.splitX + pad;
    layout.stripRight = 1.0f - inset - pad;
    layout.stripBottom = inset;
    layout.stripTop = 1.0f - inset;
    return layout;
}

constexpr float kSegmentAngle = juce::MathConstants<float>::twoPi / static_cast<float>(kNumRoots);
constexpr float kAngleHysteresis = 0.07f;     // radians (~4 degrees) past a segment edge
constexpr float kRadialHysteresis = 0.08f;    // fraction of wheel radius
constexpr float kStripHysteresis = 0.02f;     // normalised units past a band edge

// Clockwise from 12 o'clock, 0..2pi.
inline float wheelAngle(const Layout& layout, float x, float y)
{
    const float dx = x - layout.wheelX;
    const float dy = (y - layout.wheelY) * layout.aspect;
    float angle = std::atan2(dx, dy);
    if (angle < 0.0f)
        angle += juce::MathConstants<float>::twoPi;
    return angle;
}

inline float wheelDistance(const Layout& layout, float x, float y)
{
    const float dx = x - layout.wheelX;
    const float dy = (y - layout.wheelY) * layout.aspect;
    return std::sqrt(dx * dx + dy * dy);
}

// Returns the pitch class under the hand, or -1 (outside the wheel or in the hub).
// Holding `current` until the hand is clearly past its edge stops boundary flicker.
inline int rootAt(const Layout& layout, float x, float y, int current)
{
    const float angle = wheelAngle(layout, x, y);
    const float dist = wheelDistance(layout, x, y);

    if (current >= 0 && current < kNumRoots)
    {
        const float centre = static_cast<float>(current) * kSegmentAngle;
        const float offset = std::abs(std::remainder(angle - centre, juce::MathConstants<float>::twoPi));
        const float radial = kRadialHysteresis * layout.wheelRadius;

        if (offset <= 0.5f * kSegmentAngle + kAngleHysteresis
            && dist >= layout.hubRadius - radial
            && dist <= layout.wheelRadius + radial)
            return current;
    }

    if (dist < layout.hubRadius || dist > layout.wheelRadius)
        return -1;

    return static_cast<int>(std::floor((angle + 0.5f * kSegmentAngle) / kSegmentAngle)) % kNumRoots;
}

// Returns the quality band under the hand (0 = top), or -1 outside the strip.
inline int qualityAt(const Layout& layout, float x, float y, int current)
{
    const float bandHeight = (layout.stripTop - layout.stripBottom) / static_cast<float>(kNumQualities);

    if (current >= 0 && current < kNumQualities)
    {
        const float top = layout.stripTop - static_cast<float>(current) * bandHeight;
        const float bottom = top - bandHeight;
        const float m = kStripHysteresis;

        if (x >= layout.stripLeft - m && x <= layout.stripRight + m && y >= bottom - m && y <= top + m)
            return current;
    }

    if (x < layout.stripLeft || x > layout.stripRight || y < layout.stripBottom || y > layout.stripTop)
        return -1;

    return juce::jlimit(0, kNumQualities - 1, static_cast<int>((layout.stripTop - y) / bandHeight));
}
}  // namespace chord
