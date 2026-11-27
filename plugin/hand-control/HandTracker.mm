#include "HandTracker.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

#import <CoreGraphics/CoreGraphics.h>
#import <Foundation/Foundation.h>
#import <Vision/Vision.h>

namespace {
constexpr int kMaxTrackingDimension = 480;
constexpr float kMinJointConfidence = 0.22f;
constexpr float kOpennessSmooth = 0.28f;
constexpr float kFistMax = 0.74f;
constexpr float kOpenMin = 1.00f;
constexpr int kSwitchFrames = 4;

juce::Image downscaleForTracking(const juce::Image& src)
{
    const int w = src.getWidth();
    const int h = src.getHeight();

    if (w <= kMaxTrackingDimension && h <= kMaxTrackingDimension)
        return src;

    if (w >= h)
        return src.rescaled(kMaxTrackingDimension, juce::jmax(1, h * kMaxTrackingDimension / w));

    return src.rescaled(juce::jmax(1, w * kMaxTrackingDimension / h), kMaxTrackingDimension);
}

CGImageRef createCGImage(const juce::Image& juceImage)
{
    const juce::Image argb = juceImage.convertedToFormat(juce::Image::ARGB);
    const juce::Image::BitmapData src(argb, juce::Image::BitmapData::readOnly);

    const auto width = static_cast<size_t>(src.width);
    const auto height = static_cast<size_t>(src.height);
    const auto stride = static_cast<size_t>(src.lineStride);
    const auto nbytes = stride * height;

    CFDataRef cfData = CFDataCreate(kCFAllocatorDefault, src.data, static_cast<CFIndex>(nbytes));
    if (cfData == nullptr)
        return nullptr;

    CGDataProviderRef provider = CGDataProviderCreateWithCFData(cfData);
    CFRelease(cfData);

    if (provider == nullptr)
        return nullptr;

    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    CGImageRef image = CGImageCreate(width,
                                     height,
                                     8,
                                     32,
                                     stride,
                                     space,
                                     kCGBitmapByteOrder32Little | kCGImageAlphaPremultipliedFirst,
                                     provider,
                                     nullptr,
                                     false,
                                     kCGRenderingIntentDefault);
    CGColorSpaceRelease(space);
    CGDataProviderRelease(provider);
    return image;
}

struct Joint
{
    float x = 0.0f;
    float y = 0.0f;
    float confidence = 0.0f;
    bool ok = false;
};

Joint readJoint(VNHumanHandPoseObservation* observation, VNHumanHandPoseObservationJointName name)
{
    Joint joint;
    NSError* error = nil;
    VNRecognizedPoint* point = [observation recognizedPointForJointName:name error:&error];

    if (point == nil || error != nil || point.confidence < kMinJointConfidence)
        return joint;

    joint.x = static_cast<float>(point.location.x);
    joint.y = static_cast<float>(point.location.y);
    joint.confidence = static_cast<float>(point.confidence);
    joint.ok = true;
    return joint;
}

float distance(const Joint& a, const Joint& b)
{
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

float fingerOpenness(const Joint& mcp, const Joint& pip, const Joint& tip, const Joint& palm, float palmScale)
{
    if (!tip.ok || palmScale < 1.0e-4f)
        return -1.0f;

    float score = distance(tip, palm) / palmScale;

    if (mcp.ok)
        score = 0.65f * score + 0.35f * (distance(tip, mcp) / palmScale);

    if (mcp.ok && pip.ok)
    {
        const float vx = pip.x - mcp.x;
        const float vy = pip.y - mcp.y;
        const float wx = tip.x - pip.x;
        const float wy = tip.y - pip.y;
        const float n1 = std::sqrt(vx * vx + vy * vy);
        const float n2 = std::sqrt(wx * wx + wy * wy);

        if (n1 > 1.0e-5f && n2 > 1.0e-5f)
        {
            const float aligned = std::clamp((vx * wx + vy * wy) / (n1 * n2), -1.0f, 1.0f);
            const float straightness = 0.5f * (aligned + 1.0f); // 1 = straight, 0 = folded
            score = 0.8f * score + 0.2f * (straightness * 1.4f);
        }
    }

    return score;
}

float palmScaleFrom(const Joint& wrist, const Joint& indexMcp, const Joint& middleMcp, const Joint& littleMcp)
{
    float scale = 0.0f;

    if (indexMcp.ok && littleMcp.ok)
        scale = std::max(scale, distance(indexMcp, littleMcp));

    if (wrist.ok && middleMcp.ok)
        scale = std::max(scale, distance(wrist, middleMcp));

    if (indexMcp.ok && wrist.ok)
        scale = std::max(scale, distance(wrist, indexMcp));

    return scale;
}

struct RawHand
{
    HandObservation observation;
    float openness = 0.0f;
    int validFingers = 0;
    int missingTips = 0;
};

API_AVAILABLE(macos(11.0))
std::optional<RawHand> analyse(VNHumanHandPoseObservation* observation)
{
    const Joint wrist = readJoint(observation, VNHumanHandPoseObservationJointNameWrist);
    const Joint indexMcp = readJoint(observation, VNHumanHandPoseObservationJointNameIndexMCP);
    const Joint littleMcp = readJoint(observation, VNHumanHandPoseObservationJointNameLittleMCP);
    const Joint indexPip = readJoint(observation, VNHumanHandPoseObservationJointNameIndexPIP);
    const Joint indexTip = readJoint(observation, VNHumanHandPoseObservationJointNameIndexTip);
    const Joint middleMcp = readJoint(observation, VNHumanHandPoseObservationJointNameMiddleMCP);
    const Joint middlePip = readJoint(observation, VNHumanHandPoseObservationJointNameMiddlePIP);
    const Joint middleTip = readJoint(observation, VNHumanHandPoseObservationJointNameMiddleTip);
    const Joint ringMcp = readJoint(observation, VNHumanHandPoseObservationJointNameRingMCP);
    const Joint ringPip = readJoint(observation, VNHumanHandPoseObservationJointNameRingPIP);
    const Joint ringTip = readJoint(observation, VNHumanHandPoseObservationJointNameRingTip);
    const Joint littlePip = readJoint(observation, VNHumanHandPoseObservationJointNameLittlePIP);
    const Joint littleTip = readJoint(observation, VNHumanHandPoseObservationJointNameLittleTip);

    int palmCount = 0;
    float sumX = 0.0f;
    float sumY = 0.0f;
    float sumC = 0.0f;

    const Joint palmJoints[] = {wrist, indexMcp, littleMcp};
    for (const auto& joint : palmJoints)
    {
        if (!joint.ok)
            continue;

        sumX += joint.x;
        sumY += joint.y;
        sumC += joint.confidence;
        ++palmCount;
    }

    if (palmCount == 0)
        return std::nullopt;

    const float inv = 1.0f / static_cast<float>(palmCount);
    Joint palm;
    palm.x = sumX * inv;
    palm.y = sumY * inv;
    palm.ok = true;

    RawHand raw;
    raw.observation.x = std::clamp(1.0f - palm.x, 0.0f, 1.0f);
    raw.observation.y = std::clamp(palm.y, 0.0f, 1.0f);
    raw.observation.confidence = sumC * inv;

    const float scale = palmScaleFrom(wrist, indexMcp, middleMcp, littleMcp);
    const struct
    {
        Joint mcp;
        Joint pip;
        Joint tip;
        float weight;
    } fingers[] = {
        {indexMcp, indexPip, indexTip, 1.4f},
        {middleMcp, middlePip, middleTip, 1.4f},
        {ringMcp, ringPip, ringTip, 1.0f},
        {littleMcp, littlePip, littleTip, 0.9f},
    };

    float weighted = 0.0f;
    float weight = 0.0f;

    for (const auto& finger : fingers)
    {
        const float score = fingerOpenness(finger.mcp, finger.pip, finger.tip, palm, scale);
        if (score < 0.0f)
        {
            ++raw.missingTips;
            continue;
        }

        weighted += finger.weight * score;
        weight += finger.weight;
        ++raw.validFingers;
    }

    raw.openness = weight > 0.0f ? weighted / weight : 0.0f;
    return raw;
}
}  // namespace

struct GestureState
{
    HandGesture committed = HandGesture::none;
    HandGesture pending = HandGesture::none;
    int pendingFrames = 0;
    float smoothedOpenness = 0.0f;
    bool hasOpenness = false;

    HandGesture update(float openness, int validFingers, int missingTips)
    {
        if (validFingers == 0 && missingTips >= 3)
            openness = 0.40f;
        else if (validFingers == 0)
            return committed;

        if (missingTips >= 2 && validFingers <= 2)
            openness = std::min(openness, 0.55f);

        if (!hasOpenness)
        {
            smoothedOpenness = openness;
            hasOpenness = true;
        }
        else
        {
            smoothedOpenness += kOpennessSmooth * (openness - smoothedOpenness);
        }

        HandGesture raw = HandGesture::none;
        if (smoothedOpenness <= kFistMax)
            raw = HandGesture::fist;
        else if (smoothedOpenness >= kOpenMin)
            raw = HandGesture::openPalm;

        if (committed == HandGesture::fist && raw != HandGesture::openPalm)
            raw = HandGesture::fist;
        else if (committed == HandGesture::openPalm && raw != HandGesture::fist)
            raw = HandGesture::openPalm;

        if (raw == committed || raw == HandGesture::none)
        {
            pending = HandGesture::none;
            pendingFrames = 0;
            return committed;
        }

        if (raw == pending)
            ++pendingFrames;
        else
        {
            pending = raw;
            pendingFrames = 1;
        }

        if (pendingFrames >= kSwitchFrames)
        {
            committed = pending;
            pendingFrames = 0;
        }

        return committed;
    }
};

struct HandTracker::Impl
{
    VNDetectHumanHandPoseRequest* request = nil;
    int appliedMaxHands = 1;
    std::array<GestureState, 2> gestures{};
};

HandTracker::HandTracker()
    : impl_(std::make_unique<Impl>())
{
    if (@available(macOS 11.0, *))
    {
        VNDetectHumanHandPoseRequest* request = [[VNDetectHumanHandPoseRequest alloc] init];
        request.maximumHandCount = 1;
        impl_->request = request;
    }
}

HandTracker::~HandTracker() = default;

std::vector<HandObservation> HandTracker::detect(const juce::Image& frame)
{
    if (!frame.isValid() || impl_->request == nil)
        return {};

    if (@available(macOS 11.0, *))
    {
        const int maxHands = maxHands_.load();
        if (maxHands != impl_->appliedMaxHands)
        {
            impl_->request.maximumHandCount = static_cast<NSUInteger>(maxHands);
            impl_->appliedMaxHands = maxHands;
            impl_->gestures.fill(GestureState{});
        }

        @autoreleasepool
        {
            const juce::Image scaled = downscaleForTracking(frame);
            CGImageRef cgImage = createCGImage(scaled);

            if (cgImage == nullptr)
                return {};

            VNImageRequestHandler* handler =
                [[VNImageRequestHandler alloc] initWithCGImage:cgImage options:@{}];
            CGImageRelease(cgImage);

            NSError* error = nil;
            const BOOL ok = [handler performRequests:@[ impl_->request ] error:&error];

            if (!ok || error != nil)
                return {};

            NSArray* results = impl_->request.results;
            if (results == nil || results.count == 0)
                return {};

            std::vector<RawHand> raws;
            for (VNHumanHandPoseObservation* observation in results)
            {
                if (static_cast<int>(raws.size()) >= maxHands)
                    break;

                if (auto raw = analyse(observation))
                    raws.push_back(*raw);
            }

            std::sort(raws.begin(), raws.end(), [](const RawHand& a, const RawHand& b) {
                return a.observation.x < b.observation.x;
            });

            std::vector<HandObservation> hands;
            hands.reserve(raws.size());
            for (size_t i = 0; i < raws.size(); ++i)
            {
                auto& raw = raws[i];
                raw.observation.gesture = impl_->gestures[i].update(raw.openness, raw.validFingers, raw.missingTips);
                hands.push_back(raw.observation);
            }

            return hands;
        }
    }

    return {};
}
