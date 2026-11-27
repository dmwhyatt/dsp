#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

class GainPluginAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
    explicit GainPluginAudioProcessorEditor(GainPluginAudioProcessor&);
    ~GainPluginAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    GainPluginAudioProcessor& processor_;
    juce::Slider gainSlider_;
    juce::Label gainLabel_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GainPluginAudioProcessorEditor)
};
