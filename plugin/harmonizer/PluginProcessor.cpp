#include "PluginProcessor.h"

#include "PluginEditor.h"

namespace {
constexpr const char* kDryParamId = "dry";
constexpr const char* kHarmonyParamId = "harmony";
}  // namespace

HarmonizerPluginAudioProcessor::HarmonizerPluginAudioProcessor()
    : AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts_(*this, nullptr, "Parameters", createParameterLayout()) {}

const juce::String HarmonizerPluginAudioProcessor::getName() const {
    return JucePlugin_Name;
}

juce::AudioProcessorValueTreeState::ParameterLayout
HarmonizerPluginAudioProcessor::createParameterLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kDryParamId, 1},
        "Dry",
        juce::NormalisableRange<float>{0.0f, 1.0f, 0.01f},
        0.5f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kHarmonyParamId, 1},
        "Harmony",
        juce::NormalisableRange<float>{0.0f, 1.0f, 0.01f},
        0.5f));

    return layout;
}

bool HarmonizerPluginAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();

    if (output != juce::AudioChannelSet::mono() &&
        output != juce::AudioChannelSet::stereo()) {
        return false;
    }

    if (input != juce::AudioChannelSet::mono() &&
        input != juce::AudioChannelSet::stereo()) {
        return false;
    }

    if (input != output) {
        return false;
    }

    return true;
}

void HarmonizerPluginAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maxBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();
    harmonizerEffect_.prepare(spec);
}

void HarmonizerPluginAudioProcessor::releaseResources() {
    harmonizerEffect_.reset();
}

void HarmonizerPluginAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                                  juce::MidiBuffer& /*midiMessages*/) {
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();
    const auto numSamples = buffer.getNumSamples();

    if (totalNumInputChannels == 0 || numSamples == 0) {
        return;
    }

    for (auto channel = totalNumInputChannels; channel < totalNumOutputChannels; ++channel) {
        buffer.clear(channel, 0, numSamples);
    }

    if (totalNumInputChannels >= 2) {
        auto* left = buffer.getWritePointer(0);
        auto* right = buffer.getWritePointer(1);
        for (int i = 0; i < numSamples; ++i) {
            left[i] = 0.5f * (left[i] + right[i]);
        }
    }

    if (auto* dry = apvts_.getRawParameterValue(kDryParamId)) {
        harmonizerEffect_.setDryLevel(dry->load());
    }
    if (auto* harmony = apvts_.getRawParameterValue(kHarmonyParamId)) {
        harmonizerEffect_.setHarmonyLevel(harmony->load());
    }

    const auto numChannels = buffer.getNumChannels();

    for (int channel = 0; channel < numChannels; ++channel) {
        channelPointers_[static_cast<size_t>(channel)] = buffer.getWritePointer(channel);
    }

    dsp::AudioBuffer dspBuffer(channelPointers_.data(), numChannels, numSamples);
    harmonizerEffect_.process(dspBuffer);
}

juce::AudioProcessorEditor* HarmonizerPluginAudioProcessor::createEditor() {
    return new HarmonizerPluginAudioProcessorEditor(*this);
}

void HarmonizerPluginAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    if (auto state = apvts_.copyState(); auto xml = state.createXml()) {
        copyXmlToBinary(*xml, destData);
    }
}

void HarmonizerPluginAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (auto xml = getXmlFromBinary(data, sizeInBytes)) {
        apvts_.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new HarmonizerPluginAudioProcessor();
}
