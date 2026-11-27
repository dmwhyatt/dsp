#include "PluginProcessor.h"

#include "PluginEditor.h"

namespace {
constexpr const char* kGainParamId = "gain";
}  // namespace

GainPluginAudioProcessor::GainPluginAudioProcessor()
    : AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts_(*this, nullptr, "Parameters", createParameterLayout()) {}

const juce::String GainPluginAudioProcessor::getName() const {
    return JucePlugin_Name;
}

juce::AudioProcessorValueTreeState::ParameterLayout
GainPluginAudioProcessor::createParameterLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kGainParamId, 1},
        "Gain",
        juce::NormalisableRange<float>{-60.0f, 12.0f, 0.1f},
        0.0f,
        "dB"));

    return layout;
}

bool GainPluginAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() &&
        layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) {
        return false;
    }

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet()) {
        return false;
    }

    return true;
}

void GainPluginAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maxBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();
    gainEffect_.prepare(spec);
}

void GainPluginAudioProcessor::releaseResources() {
    gainEffect_.reset();
}

void GainPluginAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& /*midiMessages*/) {
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto channel = totalNumInputChannels; channel < totalNumOutputChannels; ++channel) {
        buffer.clear(channel, 0, buffer.getNumSamples());
    }

    if (auto* gainDb = apvts_.getRawParameterValue(kGainParamId)) {
        gainEffect_.setGainDecibels(gainDb->load());
    }

    const auto numChannels = buffer.getNumChannels();
    const auto numSamples = buffer.getNumSamples();

    for (int channel = 0; channel < numChannels; ++channel) {
        channelPointers_[static_cast<size_t>(channel)] = buffer.getWritePointer(channel);
    }

    dsp::AudioBuffer dspBuffer(channelPointers_.data(), numChannels, numSamples);
    gainEffect_.process(dspBuffer);
}

juce::AudioProcessorEditor* GainPluginAudioProcessor::createEditor() {
    return new GainPluginAudioProcessorEditor(*this);
}

void GainPluginAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    if (auto state = apvts_.copyState(); auto xml = state.createXml()) {
        copyXmlToBinary(*xml, destData);
    }
}

void GainPluginAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (auto xml = getXmlFromBinary(data, sizeInBytes)) {
        apvts_.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new GainPluginAudioProcessor();
}
