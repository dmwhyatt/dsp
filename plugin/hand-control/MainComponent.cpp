#include "MainComponent.h"

#include <cmath>

namespace {
constexpr const char* kSettingsChannel = "midiChannel";
constexpr const char* kSettingsOpenX = "ccOpenX";
constexpr const char* kSettingsOpenY = "ccOpenY";
constexpr const char* kSettingsPuck1X = "ccPuck1X";
constexpr const char* kSettingsPuck1Y = "ccPuck1Y";
constexpr const char* kSettingsPuck2X = "ccPuck2X";
constexpr const char* kSettingsPuck2Y = "ccPuck2Y";
constexpr const char* kSettingsRange = "rangeSize";
constexpr const char* kSettingsPuck1PosX = "puckX";
constexpr const char* kSettingsPuck1PosY = "puckY";
constexpr const char* kSettingsPuck2PosX = "puck2X";
constexpr const char* kSettingsPuck2PosY = "puck2Y";
constexpr const char* kSettingsPuck2Enabled = "puck2Enabled";
constexpr const char* kSettingsCamera = "cameraIndex";
constexpr const char* kSettingsChordEnabled = "chordEnabled";
constexpr const char* kSettingsChordOctave = "chordOctave";

const juce::Colour kBackground{0xff16161a};
const juce::Colour kPanel{0xff1e1e24};
const juce::Colour kControl{0xff2a2a32};
const juce::Colour kAccent{0xff7eb8ff};
const juce::Colour kText{0xffe8e8ee};
const juce::Colour kMarker{0xffffc857};
const juce::Colour kPuck2{0xff5ad0e6};
const juce::Colour kMuted{0xff8a8a96};
}  // namespace

void MainComponent::styleLabel(juce::Label& label)
{
    label.setColour(juce::Label::textColourId, kText);
    label.setJustificationType(juce::Justification::centredLeft);
}

void MainComponent::styleCombo(juce::ComboBox& combo)
{
    combo.setColour(juce::ComboBox::backgroundColourId, kControl);
    combo.setColour(juce::ComboBox::textColourId, kText);
    combo.setColour(juce::ComboBox::outlineColourId, kAccent.withAlpha(0.35f));
    combo.setColour(juce::ComboBox::arrowColourId, kAccent);
}

void MainComponent::setupCcSlider(juce::Slider& slider, juce::Label& label, const juce::String& name)
{
    label.setText(name, juce::dontSendNotification);
    styleLabel(label);
    addAndMakeVisible(label);

    slider.setRange(0.0, 127.0, 1.0);
    slider.setSliderStyle(juce::Slider::IncDecButtons);
    slider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 40, 22);
    slider.setNumDecimalPlacesToDisplay(0);
    slider.setColour(juce::Slider::textBoxTextColourId, kText);
    slider.setColour(juce::Slider::textBoxBackgroundColourId, kControl);
    slider.setColour(juce::Slider::textBoxOutlineColourId, kAccent.withAlpha(0.35f));
    slider.onValueChange = [this] { midiMappingChanged(); };
    addAndMakeVisible(slider);
}

MainComponent::MainComponent()
{
    setOpaque(true);

    juce::PropertiesFile::Options options;
    options.applicationName = "DspHandControl";
    options.filenameSuffix = "settings";
    options.osxLibrarySubFolder = "Application Support";
    options.folderName = "DspHandControl";
    settings_ = std::make_unique<juce::PropertiesFile>(options);

    cameraLabel_.setText("Camera", juce::dontSendNotification);
    styleLabel(cameraLabel_);
    addAndMakeVisible(cameraLabel_);

    styleCombo(cameraSelector_);
    cameraSelector_.setTextWhenNothingSelected("Select camera");
    addAndMakeVisible(cameraSelector_);

    rangeLabel_.setText("Range", juce::dontSendNotification);
    styleLabel(rangeLabel_);
    addAndMakeVisible(rangeLabel_);

    rangeSlider_.setRange(40.0, 90.0, 1.0);
    rangeSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    rangeSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 48, 22);
    rangeSlider_.setTextValueSuffix(" %");
    rangeSlider_.setNumDecimalPlacesToDisplay(0);
    rangeSlider_.setColour(juce::Slider::textBoxTextColourId, kText);
    rangeSlider_.setColour(juce::Slider::textBoxBackgroundColourId, kControl);
    rangeSlider_.setColour(juce::Slider::textBoxOutlineColourId, kAccent.withAlpha(0.35f));
    rangeSlider_.setColour(juce::Slider::thumbColourId, kAccent);
    rangeSlider_.setColour(juce::Slider::trackColourId, kAccent.withAlpha(0.35f));
    rangeSlider_.onValueChange = [this] { rangeChanged(); };
    addAndMakeVisible(rangeSlider_);

    channelLabel_.setText("Channel", juce::dontSendNotification);
    styleLabel(channelLabel_);
    addAndMakeVisible(channelLabel_);

    for (int ch = 1; ch <= 16; ++ch)
        channelSelector_.addItem("Ch " + juce::String(ch), ch);

    styleCombo(channelSelector_);
    addAndMakeVisible(channelSelector_);

    setupCcSlider(openXSlider_, openXLabel_, "Open X");
    setupCcSlider(openYSlider_, openYLabel_, "Open Y");
    setupCcSlider(puck1XSlider_, puck1XLabel_, "Puck 1 X");
    setupCcSlider(puck1YSlider_, puck1YLabel_, "Puck 1 Y");
    setupCcSlider(puck2XSlider_, puck2XLabel_, "Puck 2 X");
    setupCcSlider(puck2YSlider_, puck2YLabel_, "Puck 2 Y");

    puck2Toggle_.setColour(juce::ToggleButton::textColourId, kText);
    puck2Toggle_.setColour(juce::ToggleButton::tickColourId, kPuck2);
    puck2Toggle_.onClick = [this] { puck2Toggled(); };
    addAndMakeVisible(puck2Toggle_);

    chordToggle_.setColour(juce::ToggleButton::textColourId, kText);
    chordToggle_.setColour(juce::ToggleButton::tickColourId, kMarker);
    chordToggle_.onClick = [this] { chordToggled(); };
    addAndMakeVisible(chordToggle_);

    setupCcSlider(octaveSlider_, octaveLabel_, "Octave");
    octaveSlider_.setRange(chord::kMinOctave, chord::kMaxOctave, 1.0);
    octaveSlider_.onValueChange = [this] { octaveChanged(); };

    statusLabel_.setJustificationType(juce::Justification::centredLeft);
    statusLabel_.setColour(juce::Label::textColourId, kText);
    addAndMakeVisible(statusLabel_);

    hintLabel_.setJustificationType(juce::Justification::centredLeft);
    hintLabel_.setColour(juce::Label::textColourId, kMuted);
    hintLabel_.setFont(juce::Font{juce::FontOptions(13.0f)});
    addAndMakeVisible(hintLabel_);

    loadSettings();
    populateCameras();
    setPuck2ControlsVisible(puck2Enabled_.load());
    setChordControlsVisible(chordEnabled_.load());
    updateHint();

    channelSelector_.onChange = [this] { midiMappingChanged(); };
    cameraSelector_.onChange = [this] { openSelectedCamera(); };

    if (!midi_.open())
        statusLabel_.setText("Could not create virtual MIDI port DspHandControl.", juce::dontSendNotification);

    const auto cameras = juce::CameraDevice::getAvailableDevices();
    const int savedCamera = settings_->getIntValue(kSettingsCamera, cameras.isEmpty() ? -1 : 0);

    if (cameras.isEmpty())
    {
        cameraSelector_.setSelectedId(1, juce::dontSendNotification);
        cameraError_ = "No camera found.";
        statusLabel_.setText("No camera found.", juce::dontSendNotification);
    }
    else
    {
        const int index = juce::jlimit(0, cameras.size() - 1, savedCamera);
        cameraSelector_.setSelectedId(index + 2, juce::dontSendNotification);
        openSelectedCamera();
    }

    setSize(860, 736);
}

MainComponent::~MainComponent()
{
    saveSettings();
    closeCamera();
    midi_.close();
}

void MainComponent::populateCameras()
{
    cameraSelector_.clear(juce::dontSendNotification);
    cameraSelector_.addItem("Off", 1);

    const auto cameras = juce::CameraDevice::getAvailableDevices();
    for (int i = 0; i < cameras.size(); ++i)
    {
        auto name = cameras[i];
        if (name.isEmpty())
            name = "Camera " + juce::String(i + 1);
        cameraSelector_.addItem(name, i + 2);
    }
}

void MainComponent::loadSettings()
{
    const int channel = settings_->getIntValue(kSettingsChannel, kDefaultChannel);
    const int openX = settings_->getIntValue(kSettingsOpenX, settings_->getIntValue("ccX", kDefaultOpenX));
    const int openY = settings_->getIntValue(kSettingsOpenY, settings_->getIntValue("ccY", kDefaultOpenY));
    const int puck1X = settings_->getIntValue(kSettingsPuck1X, settings_->getIntValue("ccFistX", kDefaultPuck1X));
    const int puck1Y = settings_->getIntValue(kSettingsPuck1Y, settings_->getIntValue("ccFistY", kDefaultPuck1Y));
    const int puck2X = settings_->getIntValue(kSettingsPuck2X, kDefaultPuck2X);
    const int puck2Y = settings_->getIntValue(kSettingsPuck2Y, kDefaultPuck2Y);
    const float range = static_cast<float>(settings_->getDoubleValue(kSettingsRange, static_cast<double>(kDefaultRange)));
    const bool puck2On = settings_->getBoolValue(kSettingsPuck2Enabled, false);
    const bool chordOn = settings_->getBoolValue(kSettingsChordEnabled, false);
    const int octave = juce::jlimit(chord::kMinOctave,
                                    chord::kMaxOctave,
                                    settings_->getIntValue(kSettingsChordOctave, chord::kDefaultOctave));

    puck1_.x = static_cast<float>(settings_->getDoubleValue(kSettingsPuck1PosX, 0.42));
    puck1_.y = static_cast<float>(settings_->getDoubleValue(kSettingsPuck1PosY, 0.50));
    puck2_.x = static_cast<float>(settings_->getDoubleValue(kSettingsPuck2PosX, 0.62));
    puck2_.y = static_cast<float>(settings_->getDoubleValue(kSettingsPuck2PosY, 0.50));

    channelSelector_.setSelectedId(channel, juce::dontSendNotification);
    openXSlider_.setValue(openX, juce::dontSendNotification);
    openYSlider_.setValue(openY, juce::dontSendNotification);
    puck1XSlider_.setValue(puck1X, juce::dontSendNotification);
    puck1YSlider_.setValue(puck1Y, juce::dontSendNotification);
    puck2XSlider_.setValue(puck2X, juce::dontSendNotification);
    puck2YSlider_.setValue(puck2Y, juce::dontSendNotification);
    rangeSlider_.setValue(static_cast<double>(range * 100.0f), juce::dontSendNotification);
    puck2Toggle_.setToggleState(puck2On, juce::dontSendNotification);
    chordToggle_.setToggleState(chordOn, juce::dontSendNotification);
    octaveSlider_.setValue(octave, juce::dontSendNotification);

    midiChannel_.store(channel);
    ccOpenX_.store(openX);
    ccOpenY_.store(openY);
    ccPuck1X_.store(puck1X);
    ccPuck1Y_.store(puck1Y);
    ccPuck2X_.store(puck2X);
    ccPuck2Y_.store(puck2Y);
    rangeSize_.store(juce::jlimit(0.40f, 0.90f, range));
    puck2Enabled_.store(puck2On);
    chordEnabled_.store(chordOn);
    chordOctave_.store(octave);
    tracker_.setMaximumHandCount(chordOn ? 2 : 1);
    clampPuck(puck1_, rangeSize_.load());
    clampPuck(puck2_, rangeSize_.load());
}

void MainComponent::saveSettings()
{
    if (settings_ == nullptr)
        return;

    settings_->setValue(kSettingsChannel, channelSelector_.getSelectedId());
    settings_->setValue(kSettingsOpenX, static_cast<int>(openXSlider_.getValue()));
    settings_->setValue(kSettingsOpenY, static_cast<int>(openYSlider_.getValue()));
    settings_->setValue(kSettingsPuck1X, static_cast<int>(puck1XSlider_.getValue()));
    settings_->setValue(kSettingsPuck1Y, static_cast<int>(puck1YSlider_.getValue()));
    settings_->setValue(kSettingsPuck2X, static_cast<int>(puck2XSlider_.getValue()));
    settings_->setValue(kSettingsPuck2Y, static_cast<int>(puck2YSlider_.getValue()));
    settings_->setValue(kSettingsRange, static_cast<double>(rangeSize_.load()));
    settings_->setValue(kSettingsPuck2Enabled, puck2Enabled_.load());
    settings_->setValue(kSettingsChordEnabled, chordEnabled_.load());
    settings_->setValue(kSettingsChordOctave, chordOctave_.load());

    Puck puck1;
    Puck puck2;
    {
        const juce::ScopedLock sl(stateLock_);
        puck1 = puck1_;
        puck2 = puck2_;
    }
    settings_->setValue(kSettingsPuck1PosX, static_cast<double>(puck1.x));
    settings_->setValue(kSettingsPuck1PosY, static_cast<double>(puck1.y));
    settings_->setValue(kSettingsPuck2PosX, static_cast<double>(puck2.x));
    settings_->setValue(kSettingsPuck2PosY, static_cast<double>(puck2.y));

    const int cameraId = cameraSelector_.getSelectedId();
    settings_->setValue(kSettingsCamera, cameraId > 1 ? cameraId - 2 : -1);
    settings_->saveIfNeeded();
}

void MainComponent::midiMappingChanged()
{
    midiChannel_.store(channelSelector_.getSelectedId());
    ccOpenX_.store(static_cast<int>(openXSlider_.getValue()));
    ccOpenY_.store(static_cast<int>(openYSlider_.getValue()));
    ccPuck1X_.store(static_cast<int>(puck1XSlider_.getValue()));
    ccPuck1Y_.store(static_cast<int>(puck1YSlider_.getValue()));
    ccPuck2X_.store(static_cast<int>(puck2XSlider_.getValue()));
    ccPuck2Y_.store(static_cast<int>(puck2YSlider_.getValue()));
    midi_.resetCache();
    {
        const juce::ScopedLock sl(stateLock_);
        if (chordEnabled_.load())
            syncChordNotesLocked(true);
    }
    emitMidi();
    saveSettings();
}

void MainComponent::rangeChanged()
{
    const float range = static_cast<float>(rangeSlider_.getValue()) / 100.0f;
    rangeSize_.store(range);
    {
        const juce::ScopedLock sl(stateLock_);
        clampPuck(puck1_, range);
        clampPuck(puck2_, range);
    }
    saveSettings();
    repaint();
}

void MainComponent::puck2Toggled()
{
    const bool enabled = puck2Toggle_.getToggleState();
    puck2Enabled_.store(enabled);
    {
        const juce::ScopedLock sl(stateLock_);
        if (!enabled)
        {
            puck2_.grabbed = false;
            puck2_.canGrab = false;
        }
    }
    setPuck2ControlsVisible(enabled);
    resized();
    saveSettings();
    repaint();
}

void MainComponent::setPuck2ControlsVisible(bool visible)
{
    puck2XLabel_.setVisible(visible);
    puck2XSlider_.setVisible(visible);
    puck2YLabel_.setVisible(visible);
    puck2YSlider_.setVisible(visible);
}

void MainComponent::chordToggled()
{
    const bool enabled = chordToggle_.getToggleState();
    chordEnabled_.store(enabled);
    tracker_.setMaximumHandCount(enabled ? 2 : 1);
    {
        // Under stateLock_ so a frame being processed can't start notes after this release.
        const juce::ScopedLock sl(stateLock_);
        stopChordLocked();
        lastHand_.reset();
        handVisible_ = false;
        hasSmoothed_ = false;
        lastGesture_ = HandGesture::none;
        puck1_.grabbed = false;
        puck1_.canGrab = false;
        puck2_.grabbed = false;
        puck2_.canGrab = false;
    }
    setChordControlsVisible(enabled);
    updateHint();
    resized();
    saveSettings();
    triggerAsyncUpdate();
}

void MainComponent::octaveChanged()
{
    chordOctave_.store(static_cast<int>(octaveSlider_.getValue()));
    {
        const juce::ScopedLock sl(stateLock_);
        if (chordEnabled_.load())
            syncChordNotesLocked(false);
    }
    saveSettings();
}

void MainComponent::setChordControlsVisible(bool visible)
{
    octaveLabel_.setVisible(visible);
    octaveSlider_.setVisible(visible);
}

void MainComponent::updateHint()
{
    hintLabel_.setText(chordEnabled_.load()
                           ? "Left hand on the wheel picks the root, right hand on the strip picks the quality. "
                             "Both in place plays the chord."
                           : "Open palm aims. Close your fist on a puck to grab it. Enable Puck 2 for a second handle.",
                       juce::dontSendNotification);
}

void MainComponent::syncChordNotesLocked(bool force)
{
    const int root = rootHand_.segment;
    const int qualityIndex = qualityHand_.segment;
    const int octave = chordOctave_.load();

    if (root < 0 || qualityIndex < 0)
    {
        if (soundingRoot_ >= 0)
            midi_.releaseNotes();

        soundingRoot_ = -1;
        soundingQuality_ = -1;
        return;
    }

    if (!force && root == soundingRoot_ && qualityIndex == soundingQuality_ && octave == soundingOctave_)
        return;

    midi_.playNotes(midiChannel_.load(), chord::notes(root, qualityIndex, octave), kChordVelocity);
    soundingRoot_ = root;
    soundingQuality_ = qualityIndex;
    soundingOctave_ = octave;
}

void MainComponent::stopChordLocked()
{
    midi_.releaseNotes();
    rootHand_ = {};
    qualityHand_ = {};
    soundingRoot_ = -1;
    soundingQuality_ = -1;
}

void MainComponent::emitMidi()
{
    if (chordEnabled_.load())
        return;

    const int channel = midiChannel_.load();
    int openX = 64;
    int openY = 64;
    Puck puck1;
    Puck puck2;
    auto gesture = HandGesture::none;
    const bool puck2On = puck2Enabled_.load();

    {
        const juce::ScopedLock sl(stateLock_);
        openX = lastOpenX_;
        openY = lastOpenY_;
        puck1 = puck1_;
        puck2 = puck2_;
        gesture = lastGesture_;
    }

    if (gesture == HandGesture::openPalm)
    {
        midi_.sendIfChanged(channel, ccOpenX_.load(), openX);
        midi_.sendIfChanged(channel, ccOpenY_.load(), openY);
    }

    if (puck1.grabbed)
    {
        midi_.sendIfChanged(channel, ccPuck1X_.load(), puck1.lastX);
        midi_.sendIfChanged(channel, ccPuck1Y_.load(), puck1.lastY);
    }

    if (puck2On && puck2.grabbed)
    {
        midi_.sendIfChanged(channel, ccPuck2X_.load(), puck2.lastX);
        midi_.sendIfChanged(channel, ccPuck2Y_.load(), puck2.lastY);
    }
}

void MainComponent::closeCamera()
{
    ++cameraEpoch_;

    if (cameraDevice_ != nullptr)
        cameraDevice_->removeListener(this);

    cameraDevice_.reset();
    cameraOk_ = false;
    receivingFrames_.store(false);

    const juce::ScopedLock sl(stateLock_);
    stopChordLocked();
}

void MainComponent::openSelectedCamera()
{
    closeCamera();

    const int selected = cameraSelector_.getSelectedId();
    if (selected <= 1)
    {
        cameraError_ = {};
        {
            const juce::ScopedLock sl(stateLock_);
            previewImage_ = {};
            lastHand_.reset();
            handVisible_ = false;
            lastGesture_ = HandGesture::none;
            puck1_.grabbed = false;
            puck1_.canGrab = false;
            puck2_.grabbed = false;
            puck2_.canGrab = false;
        }
        triggerAsyncUpdate();
        return;
    }

    const int epoch = cameraEpoch_;

    juce::CameraDevice::openDeviceAsync(
        selected - 2,
        [safeThis = juce::Component::SafePointer(this), epoch](juce::CameraDevice* device, const juce::String& error) {
            juce::MessageManager::callAsync([safeThis, epoch, device, error] {
                std::unique_ptr<juce::CameraDevice> incoming(device);

                if (safeThis == nullptr || epoch != safeThis->cameraEpoch_)
                    return;

                safeThis->cameraOpened(incoming.release(), error);
            });
        },
        320,
        240,
        640,
        480,
        true);
}

void MainComponent::cameraOpened(juce::CameraDevice* device, const juce::String& error)
{
    cameraDevice_.reset(device);

    if (cameraDevice_ == nullptr)
    {
        cameraOk_ = false;
        cameraError_ = error.isNotEmpty() ? error : juce::String("Failed to open camera.");
        triggerAsyncUpdate();
        return;
    }

    cameraOk_ = true;
    cameraError_ = {};
    cameraDevice_->addListener(this);
    saveSettings();
    triggerAsyncUpdate();
}

void MainComponent::imageReceived(const juce::Image& image)
{
    if (!image.isValid())
        return;

    receivingFrames_.store(true);

    const auto hands = tracker_.detect(image);
    const juce::Image preview = image.createCopy();
    const float aspect = preview.getWidth() > 0
                             ? static_cast<float>(preview.getHeight()) / static_cast<float>(preview.getWidth())
                             : 1.0f;

    {
        const juce::ScopedLock sl(stateLock_);
        previewImage_ = preview;

        if (chordEnabled_.load())
        {
            updateChordMode(hands, aspect);
        }
        else
        {
            std::optional<HandObservation> hand;
            for (const auto& candidate : hands)
                if (!hand.has_value() || candidate.confidence > hand->confidence)
                    hand = candidate;

            updatePuckMode(hand, aspect);
        }
    }

    emitMidi();
    triggerAsyncUpdate();
}

void MainComponent::updatePuckMode(const std::optional<HandObservation>& hand, float aspect)
{
    if (hand.has_value() && hand->confidence >= kMinConfidence)
    {
        if (!hasSmoothed_)
        {
            smoothedX_ = hand->x;
            smoothedY_ = hand->y;
            hasSmoothed_ = true;
        }
        else
        {
            smoothedX_ += kSmoothing * (hand->x - smoothedX_);
            smoothedY_ += kSmoothing * (hand->y - smoothedY_);
        }

        lastHand_ = *hand;
        lastHand_->x = smoothedX_;
        lastHand_->y = smoothedY_;
        handVisible_ = true;

        const auto previousGesture = lastGesture_;
        lastGesture_ = hand->gesture;

        const float range = rangeSize_.load();
        const bool puck2On = puck2Enabled_.load();

        puck1_.canGrab = false;
        puck2_.canGrab = false;

        if (hand->gesture == HandGesture::openPalm)
        {
            puck1_.grabbed = false;
            puck2_.grabbed = false;
            puck1_.canGrab = isNearPuck(smoothedX_, smoothedY_, puck1_, aspect);
            puck2_.canGrab = puck2On && isNearPuck(smoothedX_, smoothedY_, puck2_, aspect);
            lastOpenX_ = toCc(mapThroughRange(smoothedX_, range));
            lastOpenY_ = toCc(mapThroughRange(smoothedY_, range));
        }
        else if (hand->gesture == HandGesture::fist)
        {
            if (!puck1_.grabbed && !puck2_.grabbed && previousGesture == HandGesture::openPalm)
            {
                const float d1 = puckDistance(smoothedX_, smoothedY_, puck1_, aspect);
                const float d2 = puck2On ? puckDistance(smoothedX_, smoothedY_, puck2_, aspect) : 1.0e9f;

                if (d1 <= kGrabRadius || d2 <= kGrabRadius)
                {
                    if (d1 <= d2)
                        beginGrab(puck1_, smoothedX_, smoothedY_);
                    else
                        beginGrab(puck2_, smoothedX_, smoothedY_);
                }
            }

            if (puck1_.grabbed)
                dragPuck(puck1_, smoothedX_, smoothedY_, range);
            else if (puck2On && puck2_.grabbed)
                dragPuck(puck2_, smoothedX_, smoothedY_, range);
        }
    }
    else
    {
        handVisible_ = false;
        lastGesture_ = HandGesture::none;
        puck1_.grabbed = false;
        puck1_.canGrab = false;
        puck2_.grabbed = false;
        puck2_.canGrab = false;
    }
}

void MainComponent::trackChordHand(ChordHand& chordHand, const HandObservation* observation)
{
    if (observation == nullptr)
    {
        chordHand.visible = false;
        if (++chordHand.missingFrames > kChordHoldFrames)
        {
            chordHand.smoothed = false;
            chordHand.segment = -1;
        }
        return;
    }

    if (!chordHand.smoothed)
    {
        chordHand.x = observation->x;
        chordHand.y = observation->y;
        chordHand.smoothed = true;
    }
    else
    {
        chordHand.x += kSmoothing * (observation->x - chordHand.x);
        chordHand.y += kSmoothing * (observation->y - chordHand.y);
    }

    chordHand.visible = true;
    chordHand.missingFrames = 0;
}

void MainComponent::updateChordMode(const std::vector<HandObservation>& hands, float aspect)
{
    // Whichever hand is left of the split drives the root wheel, the other one the quality strip.
    const auto layout = chord::makeLayout(rangeSize_.load(), aspect);
    const HandObservation* rootObservation = nullptr;
    const HandObservation* qualityObservation = nullptr;

    for (const auto& hand : hands)
    {
        if (hand.confidence < kMinConfidence)
            continue;

        auto& slot = hand.x < layout.splitX ? rootObservation : qualityObservation;
        if (slot == nullptr || hand.confidence > slot->confidence)
            slot = &hand;
    }

    trackChordHand(rootHand_, rootObservation);
    trackChordHand(qualityHand_, qualityObservation);

    if (rootHand_.visible)
        rootHand_.segment = chord::rootAt(layout, rootHand_.x, rootHand_.y, rootHand_.segment);
    if (qualityHand_.visible)
        qualityHand_.segment = chord::qualityAt(layout, qualityHand_.x, qualityHand_.y, qualityHand_.segment);

    handVisible_ = rootHand_.visible || qualityHand_.visible;
    lastHand_.reset();
    lastGesture_ = HandGesture::none;

    syncChordNotesLocked(false);
}

void MainComponent::handleAsyncUpdate()
{
    const juce::String midiStatus =
        midi_.isOpen() ? juce::String(MidiCcOutput::kPortName) : juce::String("MIDI unavailable");
    int openX = 0;
    int openY = 0;
    bool visible = false;
    Puck puck1;
    Puck puck2;
    auto gesture = HandGesture::none;
    const bool puck2On = puck2Enabled_.load();
    const bool chordOn = chordEnabled_.load();
    ChordHand rootHand;
    ChordHand qualityHand;
    int soundingRoot = -1;
    int soundingQuality = -1;

    {
        const juce::ScopedLock sl(stateLock_);
        visible = handVisible_;
        openX = lastOpenX_;
        openY = lastOpenY_;
        puck1 = puck1_;
        puck2 = puck2_;
        gesture = lastGesture_;
        rootHand = rootHand_;
        qualityHand = qualityHand_;
        soundingRoot = soundingRoot_;
        soundingQuality = soundingQuality_;
    }

    juce::String handStatus;
    if (cameraError_.isNotEmpty() && !cameraOk_ && !receivingFrames_.load())
        handStatus = cameraError_;
    else if (!cameraOk_ && !receivingFrames_.load())
        handStatus = "Camera off";
    else if (chordOn && soundingRoot >= 0)
    {
        handStatus = "Playing " + chord::chordName(soundingRoot, soundingQuality) + "  |  notes";
        for (const int note : chord::notes(soundingRoot, soundingQuality, chordOctave_.load()))
            handStatus << " " << note;
    }
    else if (chordOn)
    {
        const juce::String root = rootHand.segment >= 0 ? juce::String(chord::rootName(rootHand.segment))
                                  : rootHand.visible   ? juce::String("move onto the wheel")
                                                       : juce::String("no left hand");
        const juce::String quality = qualityHand.segment >= 0 ? juce::String(chord::quality(qualityHand.segment).name)
                                     : qualityHand.visible    ? juce::String("move onto the strip")
                                                              : juce::String("no right hand");
        handStatus = "Root: " + root + "  |  Quality: " + quality;
    }
    else if (puck1.grabbed)
        handStatus = "Dragging puck 1  |  X " + juce::String(puck1.lastX) + "  Y " + juce::String(puck1.lastY);
    else if (puck2On && puck2.grabbed)
        handStatus = "Dragging puck 2  |  X " + juce::String(puck2.lastX) + "  Y " + juce::String(puck2.lastY);
    else if (!visible)
        handStatus = "Hand lost - pucks holding";
    else if (puck1.canGrab || (puck2On && puck2.canGrab))
        handStatus = "Close fist to grab  |  Open X " + juce::String(openX) + "  Y " + juce::String(openY);
    else if (gesture == HandGesture::openPalm)
        handStatus = "Open - move closer to a puck  |  X " + juce::String(openX) + "  Y " + juce::String(openY);
    else if (gesture == HandGesture::fist)
        handStatus = "Fist - open near a puck to grab it";
    else
        handStatus = "Open your palm, then close it on a puck";

    statusLabel_.setText(handStatus + "  |  MIDI " + midiStatus, juce::dontSendNotification);
    repaint();
}

int MainComponent::toCc(float normalised)
{
    return juce::jlimit(0, 127, static_cast<int>(std::lround(static_cast<double>(normalised) * 127.0)));
}

float MainComponent::mapThroughRange(float value, float rangeSize)
{
    const float size = juce::jlimit(0.40f, 0.90f, rangeSize);
    const float inset = 0.5f * (1.0f - size);
    const float span = 1.0f - 2.0f * inset;

    if (span <= 1.0e-4f)
        return 0.5f;

    return juce::jlimit(0.0f, 1.0f, (value - inset) / span);
}

void MainComponent::clampPuck(Puck& puck, float range)
{
    const float size = juce::jlimit(0.40f, 0.90f, range);
    const float inset = 0.5f * (1.0f - size);
    puck.x = juce::jlimit(inset, 1.0f - inset, puck.x);
    puck.y = juce::jlimit(inset, 1.0f - inset, puck.y);
}

float MainComponent::puckDistance(float handX, float handY, const Puck& puck, float aspect)
{
    const float dx = handX - puck.x;
    const float dy = (handY - puck.y) * aspect;
    return std::sqrt(dx * dx + dy * dy);
}

bool MainComponent::isNearPuck(float handX, float handY, const Puck& puck, float aspect)
{
    return puckDistance(handX, handY, puck, aspect) <= kGrabRadius;
}

void MainComponent::beginGrab(Puck& puck, float handX, float handY)
{
    puck.grabbed = true;
    puck.grabOffsetX = puck.x - handX;
    puck.grabOffsetY = puck.y - handY;
}

void MainComponent::dragPuck(Puck& puck, float handX, float handY, float range)
{
    puck.x = handX + puck.grabOffsetX;
    puck.y = handY + puck.grabOffsetY;
    clampPuck(puck, range);
    puck.lastX = toCc(mapThroughRange(puck.x, range));
    puck.lastY = toCc(mapThroughRange(puck.y, range));
}

juce::Rectangle<float> MainComponent::rangeRectInImage(juce::Rectangle<float> imageBounds, float rangeSize)
{
    const float size = juce::jlimit(0.40f, 0.90f, rangeSize);
    const float insetX = 0.5f * (1.0f - size) * imageBounds.getWidth();
    const float insetY = 0.5f * (1.0f - size) * imageBounds.getHeight();
    return imageBounds.reduced(insetX, insetY);
}

juce::Rectangle<float> MainComponent::fittedImageBounds(juce::Rectangle<int> bounds,
                                                        int imageWidth,
                                                        int imageHeight)
{
    if (imageWidth <= 0 || imageHeight <= 0)
        return bounds.toFloat();

    const auto area = bounds.toFloat();
    const float imageAspect = static_cast<float>(imageWidth) / static_cast<float>(imageHeight);
    const float areaAspect = area.getWidth() / area.getHeight();

    if (imageAspect > areaAspect)
    {
        const float height = area.getWidth() / imageAspect;
        return {area.getX(), area.getCentreY() - height * 0.5f, area.getWidth(), height};
    }

    const float width = area.getHeight() * imageAspect;
    return {area.getCentreX() - width * 0.5f, area.getY(), width, area.getHeight()};
}

juce::Rectangle<int> MainComponent::placeLabeledSlider(juce::Rectangle<int> row,
                                                       juce::Label& label,
                                                       juce::Slider& slider,
                                                       int labelWidth,
                                                       int sliderWidth)
{
    label.setBounds(row.removeFromLeft(labelWidth));
    slider.setBounds(row.removeFromLeft(sliderWidth));
    return row;
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);

    g.setColour(kPanel);
    g.fillRoundedRectangle(previewBounds_.toFloat(), 8.0f);

    juce::Image preview;
    std::optional<HandObservation> hand;
    bool visible = false;
    Puck puck1;
    Puck puck2;
    const bool puck2On = puck2Enabled_.load();
    const bool chordOn = chordEnabled_.load();
    ChordHand rootHand;
    ChordHand qualityHand;
    bool sounding = false;

    {
        const juce::ScopedLock sl(stateLock_);
        preview = previewImage_;
        hand = lastHand_;
        visible = handVisible_;
        puck1 = puck1_;
        puck2 = puck2_;
        rootHand = rootHand_;
        qualityHand = qualityHand_;
        sounding = soundingRoot_ >= 0;
    }

    const auto imageBounds = preview.isValid()
                                 ? fittedImageBounds(previewBounds_.reduced(8), preview.getWidth(), preview.getHeight())
                                 : previewBounds_.reduced(8).toFloat();

    g.saveState();
    g.reduceClipRegion(previewBounds_);

    if (preview.isValid())
    {
        juce::Graphics::ScopedSaveState clip(g);
        g.addTransform(juce::AffineTransform::scale(-1.0f, 1.0f, imageBounds.getCentreX(), imageBounds.getCentreY()));
        g.drawImage(preview, imageBounds, juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        g.setColour(kMuted);
        g.setFont(juce::Font{juce::FontOptions(16.0f)});
        g.drawFittedText(cameraOk_ ? "Waiting for camera frames..." : "Select a camera to start",
                         previewBounds_,
                         juce::Justification::centred,
                         2);
    }

    const auto activeRange = rangeRectInImage(imageBounds, rangeSize_.load());
    g.setColour(kAccent.withAlpha(0.12f));
    g.fillRoundedRectangle(activeRange, 4.0f);
    g.setColour(kAccent.withAlpha(0.85f));
    g.drawRoundedRectangle(activeRange, 4.0f, 1.5f);

    const float tick = 8.0f;
    auto drawCorner = [&g](float x, float y, float dx, float dy) {
        g.drawLine(x, y, x + dx, y, 2.0f);
        g.drawLine(x, y, x, y + dy, 2.0f);
    };
    drawCorner(activeRange.getX(), activeRange.getY(), tick, tick);
    drawCorner(activeRange.getRight(), activeRange.getY(), -tick, tick);
    drawCorner(activeRange.getX(), activeRange.getBottom(), tick, -tick);
    drawCorner(activeRange.getRight(), activeRange.getBottom(), -tick, -tick);

    if (chordOn)
        drawChordOverlay(g, imageBounds, rootHand, qualityHand, sounding);
    else
        drawPuck(g, imageBounds, puck1, kMarker, "1");

    if (!chordOn && puck2On)
        drawPuck(g, imageBounds, puck2, kPuck2, "2");

    if (!chordOn && visible && hand.has_value())
    {
        const float mx = imageBounds.getX() + hand->x * imageBounds.getWidth();
        const float my = imageBounds.getY() + (1.0f - hand->y) * imageBounds.getHeight();
        const juce::Rectangle<float> palm(mx - 8.0f, my - 8.0f, 16.0f, 16.0f);

        g.setColour(kText.withAlpha(0.85f));
        g.drawEllipse(palm, 2.0f);

        const Puck* grabbedPuck = puck1.grabbed ? &puck1 : (puck2On && puck2.grabbed ? &puck2 : nullptr);
        if (grabbedPuck != nullptr)
        {
            const float px = imageBounds.getX() + grabbedPuck->x * imageBounds.getWidth();
            const float py = imageBounds.getY() + (1.0f - grabbedPuck->y) * imageBounds.getHeight();
            g.setColour((puck1.grabbed ? kMarker : kPuck2).withAlpha(0.6f));
            g.drawLine(mx, my, px, py, 1.5f);
        }

        g.setColour(kText);
        g.setFont(juce::Font{juce::FontOptions(15.0f, juce::Font::bold)});
        juce::String label = toString(hand->gesture);
        if (puck1.grabbed)
            label = "Puck 1";
        else if (puck2On && puck2.grabbed)
            label = "Puck 2";
        g.drawSingleLineText(label, static_cast<int>(mx + 14.0f), static_cast<int>(my + 5.0f));
    }

    g.restoreState();

    g.setColour(kAccent.withAlpha(0.35f));
    g.drawRoundedRectangle(previewBounds_.toFloat(), 8.0f, 1.0f);
}

void MainComponent::drawChordOverlay(juce::Graphics& g,
                                     juce::Rectangle<float> imageBounds,
                                     const ChordHand& rootHand,
                                     const ChordHand& qualityHand,
                                     bool sounding) const
{
    const float width = imageBounds.getWidth();
    const float height = imageBounds.getHeight();
    if (width < 1.0f || height < 1.0f)
        return;

    const auto layout = chord::makeLayout(rangeSize_.load(), height / width);
    auto toScreen = [&imageBounds, width, height](float nx, float ny) {
        return juce::Point<float>(imageBounds.getX() + nx * width, imageBounds.getY() + (1.0f - ny) * height);
    };

    const auto active = rangeRectInImage(imageBounds, rangeSize_.load());
    g.setColour(kAccent.withAlpha(0.30f));
    const float dashes[] = {4.0f, 4.0f};
    const float splitX = toScreen(layout.splitX, 0.5f).x;
    g.drawDashedLine({splitX, active.getY() + 6.0f, splitX, active.getBottom() - 6.0f},
                     dashes,
                     2,
                     1.0f);

    // Root wheel.
    const auto centre = toScreen(layout.wheelX, layout.wheelY);
    const float radius = layout.wheelRadius * width;
    const float hub = layout.hubRadius * width;
    const float labelRadius = 0.5f * (radius + hub);
    const auto wheelBox = juce::Rectangle<float>(radius * 2.0f, radius * 2.0f).withCentre(centre);
    g.setFont(juce::Font{juce::FontOptions(juce::jmax(11.0f, radius * 0.15f), juce::Font::bold)});

    for (int i = 0; i < chord::kNumRoots; ++i)
    {
        const float mid = static_cast<float>(i) * chord::kSegmentAngle;
        juce::Path wedge;
        wedge.addPieSegment(wheelBox,
                            mid - 0.5f * chord::kSegmentAngle,
                            mid + 0.5f * chord::kSegmentAngle,
                            hub / radius);

        const bool selected = i == rootHand.segment;
        g.setColour(selected ? kMarker.withAlpha(sounding ? 0.85f : 0.55f) : kPanel.withAlpha(0.55f));
        g.fillPath(wedge);
        g.setColour(kAccent.withAlpha(0.45f));
        g.strokePath(wedge, juce::PathStrokeType(1.0f));

        const juce::Point<float> labelPos(centre.x + labelRadius * std::sin(mid),
                                          centre.y - labelRadius * std::cos(mid));
        g.setColour(selected ? kBackground : kText);
        g.drawText(chord::rootName(i),
                   juce::Rectangle<float>(40.0f, 20.0f).withCentre(labelPos),
                   juce::Justification::centred,
                   false);
    }

    if (sounding)
    {
        g.setColour(kText);
        g.setFont(juce::Font{juce::FontOptions(juce::jmax(12.0f, hub * 0.55f), juce::Font::bold)});
        g.drawFittedText(chord::chordName(rootHand.segment, qualityHand.segment),
                         juce::Rectangle<float>(hub * 2.0f, hub * 2.0f).withCentre(centre).toNearestInt(),
                         juce::Justification::centred,
                         1);
    }

    // Quality strip, top to bottom.
    const auto stripTopLeft = toScreen(layout.stripLeft, layout.stripTop);
    const auto stripBottomRight = toScreen(layout.stripRight, layout.stripBottom);
    const auto strip = juce::Rectangle<float>(stripTopLeft, stripBottomRight);
    const float bandHeight = strip.getHeight() / static_cast<float>(chord::kNumQualities);
    g.setFont(juce::Font{juce::FontOptions(juce::jmax(13.0f, bandHeight * 0.28f), juce::Font::bold)});

    for (int i = 0; i < chord::kNumQualities; ++i)
    {
        const auto band = strip.withY(strip.getY() + static_cast<float>(i) * bandHeight)
                              .withHeight(bandHeight)
                              .reduced(2.0f);
        const bool selected = i == qualityHand.segment;
        g.setColour(selected ? kPuck2.withAlpha(sounding ? 0.85f : 0.55f) : kPanel.withAlpha(0.55f));
        g.fillRoundedRectangle(band, 6.0f);
        g.setColour(kAccent.withAlpha(0.45f));
        g.drawRoundedRectangle(band, 6.0f, 1.0f);
        g.setColour(selected ? kBackground : kText);
        g.drawText(chord::quality(i).name, band, juce::Justification::centred, false);
    }

    // Hand markers.
    auto drawHand = [&g, &toScreen](const ChordHand& chordHand, juce::Colour colour) {
        if (!chordHand.visible)
            return;

        const auto p = toScreen(chordHand.x, chordHand.y);
        g.setColour(kBackground.withAlpha(0.6f));
        g.drawEllipse(juce::Rectangle<float>(20.0f, 20.0f).withCentre(p), 4.0f);
        g.setColour(colour);
        g.drawEllipse(juce::Rectangle<float>(18.0f, 18.0f).withCentre(p), 2.5f);
    };
    drawHand(rootHand, kMarker);
    drawHand(qualityHand, kPuck2);
}

void MainComponent::drawPuck(juce::Graphics& g,
                             juce::Rectangle<float> imageBounds,
                             const Puck& puck,
                             juce::Colour colour,
                             const juce::String& caption) const
{
    const float px = imageBounds.getX() + puck.x * imageBounds.getWidth();
    const float py = imageBounds.getY() + (1.0f - puck.y) * imageBounds.getHeight();
    const float grabPx = kGrabRadius * imageBounds.getWidth();
    const juce::Rectangle<float> body(px - 12.0f, py - 12.0f, 24.0f, 24.0f);

    if (!puck.grabbed)
    {
        g.setColour(colour.withAlpha(puck.canGrab ? 0.45f : 0.22f));
        g.drawEllipse(px - grabPx, py - grabPx, grabPx * 2.0f, grabPx * 2.0f, puck.canGrab ? 2.0f : 1.2f);
    }

    g.setColour(puck.grabbed || puck.canGrab ? colour : colour.withMultipliedBrightness(0.85f));
    g.fillEllipse(body);
    g.setColour(juce::Colours::white.withAlpha(puck.grabbed ? 0.9f : 0.55f));
    g.drawEllipse(body.expanded(puck.grabbed ? 6.0f : 3.0f), puck.grabbed ? 2.5f : 1.5f);

    g.setColour(kBackground);
    g.setFont(juce::Font{juce::FontOptions(13.0f, juce::Font::bold)});
    g.drawText(caption, body.toNearestInt(), juce::Justification::centred, false);
}

void MainComponent::resized()
{
    auto area = getLocalBounds().reduced(16);

    auto top = area.removeFromTop(28);
    cameraLabel_.setBounds(top.removeFromLeft(64));
    rangeSlider_.setBounds(top.removeFromRight(180));
    rangeLabel_.setBounds(top.removeFromRight(52));
    top.removeFromRight(12);
    cameraSelector_.setBounds(top);

    area.removeFromTop(12);
    const int bottomHeight = 148 + 36 + (puck2Enabled_.load() ? 36 : 0);
    auto bottom = area.removeFromBottom(bottomHeight);
    area.removeFromBottom(12);
    previewBounds_ = area;

    auto openRow = bottom.removeFromTop(28);
    channelLabel_.setBounds(openRow.removeFromLeft(64));
    channelSelector_.setBounds(openRow.removeFromLeft(90));
    openRow.removeFromLeft(16);
    openRow = placeLabeledSlider(openRow, openXLabel_, openXSlider_, 64, 100);
    openRow.removeFromLeft(16);
    placeLabeledSlider(openRow, openYLabel_, openYSlider_, 64, 100);

    bottom.removeFromTop(8);
    auto puck1Row = bottom.removeFromTop(28);
    puck2Toggle_.setBounds(puck1Row.removeFromLeft(64 + 90));
    puck1Row.removeFromLeft(16);
    puck1Row = placeLabeledSlider(puck1Row, puck1XLabel_, puck1XSlider_, 64, 100);
    puck1Row.removeFromLeft(16);
    placeLabeledSlider(puck1Row, puck1YLabel_, puck1YSlider_, 64, 100);

    if (puck2Enabled_.load())
    {
        bottom.removeFromTop(8);
        auto puck2Row = bottom.removeFromTop(28);
        puck2Row.removeFromLeft(64 + 90 + 16);
        puck2Row = placeLabeledSlider(puck2Row, puck2XLabel_, puck2XSlider_, 64, 100);
        puck2Row.removeFromLeft(16);
        placeLabeledSlider(puck2Row, puck2YLabel_, puck2YSlider_, 64, 100);
    }

    bottom.removeFromTop(8);
    auto chordRow = bottom.removeFromTop(28);
    chordToggle_.setBounds(chordRow.removeFromLeft(64 + 90));
    chordRow.removeFromLeft(16);
    placeLabeledSlider(chordRow, octaveLabel_, octaveSlider_, 64, 100);

    bottom.removeFromTop(10);
    statusLabel_.setBounds(bottom.removeFromTop(24));
    bottom.removeFromTop(4);
    hintLabel_.setBounds(bottom.removeFromTop(24));
}
