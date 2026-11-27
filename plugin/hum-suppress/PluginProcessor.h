#pragma once

#include <array>

#include <juce_audio_processors/juce_audio_processors.h>

#include "dsp/effects/HumSuppressorEffect.hpp"

class HumSuppressorPluginAudioProcessor : public juce::AudioProcessor {
public:
    HumSuppressorPluginAudioProcessor();
    ~HumSuppressorPluginAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override;

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& apvts() { return apvts_; }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    static constexpr int kMaxChannels = 32;

    dsp::HumSuppressorEffect effect_;
    juce::AudioProcessorValueTreeState apvts_;
    std::array<float*, kMaxChannels> channelPointers_{};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HumSuppressorPluginAudioProcessor)
};
