#pragma once

#include <atomic>
#include <optional>
#include <vector>

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_video/juce_video.h>

#include "ChordMode.h"
#include "HandTracker.h"
#include "MidiCcOutput.h"

class MainComponent final : public juce::Component,
                            private juce::CameraDevice::Listener,
                            private juce::AsyncUpdater
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct Puck
    {
        float x = 0.5f;
        float y = 0.5f;
        float grabOffsetX = 0.0f;
        float grabOffsetY = 0.0f;
        bool grabbed = false;
        bool canGrab = false;
        int lastX = 64;
        int lastY = 64;
    };

    struct ChordHand
    {
        float x = 0.5f;
        float y = 0.5f;
        bool smoothed = false;
        bool visible = false;
        int missingFrames = 0;
        int segment = -1;
    };

    static constexpr int kDefaultChannel = 1;
    static constexpr int kDefaultOpenX = 20;
    static constexpr int kDefaultOpenY = 21;
    static constexpr int kDefaultPuck1X = 22;
    static constexpr int kDefaultPuck1Y = 23;
    static constexpr int kDefaultPuck2X = 24;
    static constexpr int kDefaultPuck2Y = 25;
    static constexpr float kDefaultRange = 0.70f;
    static constexpr float kSmoothing = 0.32f;
    static constexpr float kMinConfidence = 0.25f;
    static constexpr float kGrabRadius = 0.13f;
    static constexpr int kChordHoldFrames = 4;
    static constexpr int kChordVelocity = 100;

    void styleCombo(juce::ComboBox& combo);
    void styleLabel(juce::Label& label);
    void setupCcSlider(juce::Slider& slider, juce::Label& label, const juce::String& name);
    void populateCameras();
    void openSelectedCamera();
    void closeCamera();
    void cameraOpened(juce::CameraDevice* device, const juce::String& error);
    void imageReceived(const juce::Image& image) override;
    void handleAsyncUpdate() override;
    void loadSettings();
    void saveSettings();
    void midiMappingChanged();
    void rangeChanged();
    void puck2Toggled();
    void emitMidi();
    void setPuck2ControlsVisible(bool visible);
    void chordToggled();
    void octaveChanged();
    void setChordControlsVisible(bool visible);
    void updateHint();
    void updatePuckMode(const std::optional<HandObservation>& hand, float aspect);
    void updateChordMode(const std::vector<HandObservation>& hands, float aspect);
    void syncChordNotesLocked(bool force);
    void stopChordLocked();
    static void trackChordHand(ChordHand& chordHand, const HandObservation* observation);
    void drawChordOverlay(juce::Graphics& g,
                          juce::Rectangle<float> imageBounds,
                          const ChordHand& rootHand,
                          const ChordHand& qualityHand,
                          bool sounding) const;
    static void clampPuck(Puck& puck, float range);
    static float puckDistance(float handX, float handY, const Puck& puck, float aspect);
    static bool isNearPuck(float handX, float handY, const Puck& puck, float aspect);
    static void beginGrab(Puck& puck, float handX, float handY);
    static void dragPuck(Puck& puck, float handX, float handY, float range);
    void drawPuck(juce::Graphics& g,
                  juce::Rectangle<float> imageBounds,
                  const Puck& puck,
                  juce::Colour colour,
                  const juce::String& caption) const;

    static int toCc(float normalised);
    static float mapThroughRange(float value, float rangeSize);
    static juce::Rectangle<float> rangeRectInImage(juce::Rectangle<float> imageBounds, float rangeSize);
    static juce::Rectangle<float> fittedImageBounds(juce::Rectangle<int> bounds,
                                                    int imageWidth,
                                                    int imageHeight);
    static juce::Rectangle<int> placeLabeledSlider(juce::Rectangle<int> row,
                                                   juce::Label& label,
                                                   juce::Slider& slider,
                                                   int labelWidth,
                                                   int sliderWidth);

    juce::ComboBox cameraSelector_;
    juce::Label cameraLabel_;
    juce::Slider rangeSlider_;
    juce::Label rangeLabel_;
    juce::ComboBox channelSelector_;
    juce::Label channelLabel_;
    juce::ToggleButton puck2Toggle_{"Puck 2"};
    juce::ToggleButton chordToggle_{"Chord mode"};
    juce::Slider octaveSlider_;
    juce::Label octaveLabel_;
    juce::Slider openXSlider_;
    juce::Label openXLabel_;
    juce::Slider openYSlider_;
    juce::Label openYLabel_;
    juce::Slider puck1XSlider_;
    juce::Label puck1XLabel_;
    juce::Slider puck1YSlider_;
    juce::Label puck1YLabel_;
    juce::Slider puck2XSlider_;
    juce::Label puck2XLabel_;
    juce::Slider puck2YSlider_;
    juce::Label puck2YLabel_;
    juce::Label statusLabel_;
    juce::Label hintLabel_;

    juce::Rectangle<int> previewBounds_;

    std::unique_ptr<juce::CameraDevice> cameraDevice_;
    std::unique_ptr<juce::PropertiesFile> settings_;
    int cameraEpoch_ = 0;

    HandTracker tracker_;
    MidiCcOutput midi_;

    juce::CriticalSection stateLock_;
    juce::Image previewImage_;
    std::optional<HandObservation> lastHand_;
    bool handVisible_ = false;
    bool cameraOk_ = false;
    juce::String cameraError_;
    float smoothedX_ = 0.5f;
    float smoothedY_ = 0.5f;
    bool hasSmoothed_ = false;
    int lastOpenX_ = 64;
    int lastOpenY_ = 64;
    HandGesture lastGesture_ = HandGesture::none;
    Puck puck1_{};
    Puck puck2_{};
    ChordHand rootHand_{};
    ChordHand qualityHand_{};
    int soundingRoot_ = -1;
    int soundingQuality_ = -1;
    int soundingOctave_ = chord::kDefaultOctave;

    std::atomic<int> midiChannel_{kDefaultChannel};
    std::atomic<int> ccOpenX_{kDefaultOpenX};
    std::atomic<int> ccOpenY_{kDefaultOpenY};
    std::atomic<int> ccPuck1X_{kDefaultPuck1X};
    std::atomic<int> ccPuck1Y_{kDefaultPuck1Y};
    std::atomic<int> ccPuck2X_{kDefaultPuck2X};
    std::atomic<int> ccPuck2Y_{kDefaultPuck2Y};
    std::atomic<float> rangeSize_{kDefaultRange};
    std::atomic<bool> puck2Enabled_{false};
    std::atomic<bool> chordEnabled_{false};
    std::atomic<int> chordOctave_{chord::kDefaultOctave};
    std::atomic<bool> receivingFrames_{false};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
