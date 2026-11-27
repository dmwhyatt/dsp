#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

class HarmonizerPluginAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
    explicit HarmonizerPluginAudioProcessorEditor(HarmonizerPluginAudioProcessor&);
    ~HarmonizerPluginAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    HarmonizerPluginAudioProcessor& processor_;
    juce::Slider drySlider_;
    juce::Slider harmonySlider_;
    juce::Label dryLabel_;
    juce::Label harmonyLabel_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dryAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> harmonyAttachment_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonizerPluginAudioProcessorEditor)
};
