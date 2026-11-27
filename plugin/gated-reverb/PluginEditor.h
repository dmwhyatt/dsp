#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

class GatedReverbPluginAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
    explicit GatedReverbPluginAudioProcessorEditor(GatedReverbPluginAudioProcessor&);
    ~GatedReverbPluginAudioProcessorEditor() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void setupSlider(juce::Slider& slider,
                     juce::Label& label,
                     const juce::String& labelText,
                     const juce::String& paramId,
                     const juce::String& suffix = {});

    GatedReverbPluginAudioProcessor& processor_;

    juce::Slider mixSlider_;
    juce::Slider decaySlider_;
    juce::Slider thresholdSlider_;
    juce::Slider driveSlider_;
    juce::Slider chopSlider_;
    juce::Slider toneSlider_;

    juce::Label mixLabel_;
    juce::Label decayLabel_;
    juce::Label thresholdLabel_;
    juce::Label driveLabel_;
    juce::Label chopLabel_;
    juce::Label toneLabel_;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> decayAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> thresholdAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> chopAttachment_;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> toneAttachment_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GatedReverbPluginAudioProcessorEditor)
};
