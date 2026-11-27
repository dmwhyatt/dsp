#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

class HumSuppressorPluginAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
    explicit HumSuppressorPluginAudioProcessorEditor(HumSuppressorPluginAudioProcessor&);
    ~HumSuppressorPluginAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void setupSlider(juce::Slider& slider,
                     juce::Label& label,
                     const juce::String& labelText,
                     const juce::String& suffix = {});

    HumSuppressorPluginAudioProcessor& processor_;

    juce::Slider thresholdSlider_;
    juce::Slider floorSlider_;
    juce::Slider attackSlider_;
    juce::Slider releaseSlider_;
    juce::Slider holdSlider_;
    juce::Slider highpassSlider_;

    juce::Label thresholdLabel_;
    juce::Label floorLabel_;
    juce::Label attackLabel_;
    juce::Label releaseLabel_;
    juce::Label holdLabel_;
    juce::Label highpassLabel_;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> thresholdAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> floorAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> releaseAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> holdAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> highpassAttachment_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HumSuppressorPluginAudioProcessorEditor)
};
