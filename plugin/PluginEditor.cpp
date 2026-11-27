#include "PluginEditor.h"

namespace {
constexpr const char* kGainParamId = "gain";
}  // namespace

GainPluginAudioProcessorEditor::GainPluginAudioProcessorEditor(
    GainPluginAudioProcessor& audioProcessor)
    : AudioProcessorEditor(&audioProcessor)
    , processor_(audioProcessor) {
    gainSlider_.setSliderStyle(juce::Slider::LinearVertical);
    gainSlider_.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 18);
    gainSlider_.setTextValueSuffix(" dB");
    addAndMakeVisible(gainSlider_);

    gainLabel_.setText("Gain", juce::dontSendNotification);
    gainLabel_.setJustificationType(juce::Justification::centred);
    gainLabel_.attachToComponent(&gainSlider_, false);
    addAndMakeVisible(gainLabel_);

    gainAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor_.apvts(), kGainParamId, gainSlider_);

    setSize(200, 320);
}

void GainPluginAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
}

void GainPluginAudioProcessorEditor::resized() {
    auto area = getLocalBounds().reduced(24);
    gainSlider_.setBounds(area.removeFromBottom(area.getHeight() - 28));
}
