#include "PluginEditor.h"

namespace {
constexpr const char* kDryParamId = "dry";
constexpr const char* kHarmonyParamId = "harmony";
}  // namespace

HarmonizerPluginAudioProcessorEditor::HarmonizerPluginAudioProcessorEditor(
    HarmonizerPluginAudioProcessor& audioProcessor)
    : AudioProcessorEditor(&audioProcessor)
    , processor_(audioProcessor) {
    for (auto* slider : {&drySlider_, &harmonySlider_}) {
        slider->setSliderStyle(juce::Slider::LinearVertical);
        slider->setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 18);
        addAndMakeVisible(slider);
    }

    dryLabel_.setText("Dry", juce::dontSendNotification);
    dryLabel_.setJustificationType(juce::Justification::centred);
    dryLabel_.attachToComponent(&drySlider_, false);
    addAndMakeVisible(dryLabel_);

    harmonyLabel_.setText("Harmony", juce::dontSendNotification);
    harmonyLabel_.setJustificationType(juce::Justification::centred);
    harmonyLabel_.attachToComponent(&harmonySlider_, false);
    addAndMakeVisible(harmonyLabel_);

    dryAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kDryParamId, drySlider_);
    harmonyAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kHarmonyParamId, harmonySlider_);

    setSize(280, 320);
}

void HarmonizerPluginAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
}

void HarmonizerPluginAudioProcessorEditor::resized() {
    auto area = getLocalBounds().reduced(24);
    const int labelHeight = 28;
    auto sliderArea = area.withTrimmedTop(labelHeight);

    drySlider_.setBounds(sliderArea.removeFromLeft(sliderArea.getWidth() / 2).reduced(8));
    harmonySlider_.setBounds(sliderArea.reduced(8));
}
