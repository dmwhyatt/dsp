#include "PluginEditor.h"

namespace {
constexpr const char* kMixParamId = "mix";
constexpr const char* kDecayParamId = "decay";
constexpr const char* kThresholdParamId = "threshold";
constexpr const char* kDriveParamId = "drive";
constexpr const char* kGateReleaseParamId = "gateRelease";
constexpr const char* kToneParamId = "tone";
}  // namespace

GatedReverbPluginAudioProcessorEditor::GatedReverbPluginAudioProcessorEditor(
    GatedReverbPluginAudioProcessor& audioProcessor)
    : AudioProcessorEditor(&audioProcessor)
    , processor_(audioProcessor) {
    setupSlider(mixSlider_, mixLabel_, "Mix", kMixParamId);
    setupSlider(decaySlider_, decayLabel_, "Size", kDecayParamId, " s");
    setupSlider(thresholdSlider_, thresholdLabel_, "Gate", kThresholdParamId, " dB");
    setupSlider(driveSlider_, driveLabel_, "Drive", kDriveParamId);
    setupSlider(chopSlider_, chopLabel_, "Chop", kGateReleaseParamId, " s");
    setupSlider(toneSlider_, toneLabel_, "Tone", kToneParamId);

    mixAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kMixParamId, mixSlider_);
    decayAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kDecayParamId, decaySlider_);
    thresholdAttachment_ =
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor_.apvts(), kThresholdParamId, thresholdSlider_);
    driveAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kDriveParamId, driveSlider_);
    chopAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kGateReleaseParamId, chopSlider_);
    toneAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kToneParamId, toneSlider_);

    setSize(520, 300);
}

void GatedReverbPluginAudioProcessorEditor::setupSlider(juce::Slider& slider,
                                                        juce::Label& label,
                                                        const juce::String& labelText,
                                                        const juce::String& paramId,
                                                        const juce::String& suffix) {
    (void)paramId;
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 16);
    if (suffix.isNotEmpty()) {
        slider.setTextValueSuffix(suffix);
    }
    addAndMakeVisible(slider);

    label.setText(labelText, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.attachToComponent(&slider, false);
    addAndMakeVisible(label);
}

void GatedReverbPluginAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
    g.setColour(juce::Colours::white.withAlpha(0.85f));
    g.setFont(15.0f);
    g.drawText("Gated Reverb", getLocalBounds().removeFromTop(28),
               juce::Justification::centred);
}

void GatedReverbPluginAudioProcessorEditor::resized() {
    auto area = getLocalBounds().reduced(12);
    area.removeFromTop(28);

    const int sliderWidth = area.getWidth() / 6;
    auto place = [&](juce::Slider& slider) {
        slider.setBounds(area.removeFromLeft(sliderWidth).reduced(4));
    };

    place(mixSlider_);
    place(decaySlider_);
    place(thresholdSlider_);
    place(driveSlider_);
    place(chopSlider_);
    place(toneSlider_);
}
