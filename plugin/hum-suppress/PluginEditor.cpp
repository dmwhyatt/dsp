#include "PluginEditor.h"

namespace {
constexpr const char* kThresholdParamId = "threshold";
constexpr const char* kFloorParamId = "floor";
constexpr const char* kAttackParamId = "attack";
constexpr const char* kReleaseParamId = "release";
constexpr const char* kHoldParamId = "hold";
constexpr const char* kHighpassParamId = "highpass";
}  // namespace

HumSuppressorPluginAudioProcessorEditor::HumSuppressorPluginAudioProcessorEditor(
    HumSuppressorPluginAudioProcessor& audioProcessor)
    : AudioProcessorEditor(&audioProcessor)
    , processor_(audioProcessor) {
    setupSlider(thresholdSlider_, thresholdLabel_, "Threshold", " dB");
    setupSlider(floorSlider_, floorLabel_, "Floor", " dB");
    setupSlider(attackSlider_, attackLabel_, "Attack", " ms");
    setupSlider(releaseSlider_, releaseLabel_, "Release", " ms");
    setupSlider(holdSlider_, holdLabel_, "Hold", " ms");
    setupSlider(highpassSlider_, highpassLabel_, "HPF", " Hz");

    thresholdAttachment_ =
        std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor_.apvts(), kThresholdParamId, thresholdSlider_);
    floorAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kFloorParamId, floorSlider_);
    attackAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kAttackParamId, attackSlider_);
    releaseAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kReleaseParamId, releaseSlider_);
    holdAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kHoldParamId, holdSlider_);
    highpassAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kHighpassParamId, highpassSlider_);

    setSize(520, 300);
}

void HumSuppressorPluginAudioProcessorEditor::setupSlider(juce::Slider& slider,
                                                          juce::Label& label,
                                                          const juce::String& labelText,
                                                          const juce::String& suffix) {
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

void HumSuppressorPluginAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
    g.setColour(juce::Colours::white.withAlpha(0.85f));
    g.setFont(15.0f);
    g.drawText("Hum Suppress", getLocalBounds().removeFromTop(28),
               juce::Justification::centred);
}

void HumSuppressorPluginAudioProcessorEditor::resized() {
    auto area = getLocalBounds().reduced(12);
    area.removeFromTop(28);

    const int sliderWidth = area.getWidth() / 6;
    auto place = [&](juce::Slider& slider) {
        slider.setBounds(area.removeFromLeft(sliderWidth).reduced(4));
    };

    place(thresholdSlider_);
    place(floorSlider_);
    place(attackSlider_);
    place(releaseSlider_);
    place(holdSlider_);
    place(highpassSlider_);
}
