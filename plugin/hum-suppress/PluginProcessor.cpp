#include "PluginProcessor.h"

#include "PluginEditor.h"

namespace {
constexpr const char* kThresholdParamId = "threshold";
constexpr const char* kFloorParamId = "floor";
constexpr const char* kAttackParamId = "attack";
constexpr const char* kReleaseParamId = "release";
constexpr const char* kHoldParamId = "hold";
constexpr const char* kHighpassParamId = "highpass";
}  // namespace

HumSuppressorPluginAudioProcessor::HumSuppressorPluginAudioProcessor()
    : AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts_(*this, nullptr, "Parameters", createParameterLayout()) {}

const juce::String HumSuppressorPluginAudioProcessor::getName() const {
    return JucePlugin_Name;
}

juce::AudioProcessorValueTreeState::ParameterLayout
HumSuppressorPluginAudioProcessor::createParameterLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kThresholdParamId, 1},
        "Threshold",
        juce::NormalisableRange<float>{-80.0f, -20.0f, 0.1f},
        -48.0f,
        "dB"));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kFloorParamId, 1},
        "Floor",
        juce::NormalisableRange<float>{-100.0f, -20.0f, 0.1f},
        -80.0f,
        "dB"));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kAttackParamId, 1},
        "Attack",
        juce::NormalisableRange<float>{0.1f, 50.0f, 0.1f},
        2.0f,
        "ms"));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kReleaseParamId, 1},
        "Release",
        juce::NormalisableRange<float>{5.0f, 500.0f, 1.0f},
        80.0f,
        "ms"));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kHoldParamId, 1},
        "Hold",
        juce::NormalisableRange<float>{0.0f, 100.0f, 0.5f},
        15.0f,
        "ms"));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kHighpassParamId, 1},
        "HPF",
        juce::NormalisableRange<float>{0.0f, 200.0f, 1.0f},
        90.0f,
        "Hz"));

    return layout;
}

bool HumSuppressorPluginAudioProcessor::isBusesLayoutSupported(
    const BusesLayout& layouts) const {
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() &&
        layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) {
        return false;
    }

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet()) {
        return false;
    }

    return true;
}

void HumSuppressorPluginAudioProcessor::prepareToPlay(double sampleRate,
                                                      int samplesPerBlock) {
    dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maxBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();
    effect_.prepare(spec);
}

void HumSuppressorPluginAudioProcessor::releaseResources() {
    effect_.reset();
}

void HumSuppressorPluginAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                                     juce::MidiBuffer& /*midiMessages*/) {
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto channel = totalNumInputChannels; channel < totalNumOutputChannels; ++channel) {
        buffer.clear(channel, 0, buffer.getNumSamples());
    }

    if (auto* threshold = apvts_.getRawParameterValue(kThresholdParamId)) {
        effect_.setThresholdDecibels(threshold->load());
    }
    if (auto* floor = apvts_.getRawParameterValue(kFloorParamId)) {
        effect_.setFloorDecibels(floor->load());
    }
    if (auto* attack = apvts_.getRawParameterValue(kAttackParamId)) {
        effect_.setAttackSeconds(attack->load() * 0.001f);
    }
    if (auto* release = apvts_.getRawParameterValue(kReleaseParamId)) {
        effect_.setReleaseSeconds(release->load() * 0.001f);
    }
    if (auto* hold = apvts_.getRawParameterValue(kHoldParamId)) {
        effect_.setHoldSeconds(hold->load() * 0.001f);
    }
    if (auto* highpass = apvts_.getRawParameterValue(kHighpassParamId)) {
        effect_.setHighpassHz(highpass->load());
    }

    const auto numChannels = buffer.getNumChannels();
    const auto numSamples = buffer.getNumSamples();

    for (int channel = 0; channel < numChannels; ++channel) {
        channelPointers_[static_cast<size_t>(channel)] = buffer.getWritePointer(channel);
    }

    dsp::AudioBuffer dspBuffer(channelPointers_.data(), numChannels, numSamples);
    effect_.process(dspBuffer);
}

juce::AudioProcessorEditor* HumSuppressorPluginAudioProcessor::createEditor() {
    return new HumSuppressorPluginAudioProcessorEditor(*this);
}

void HumSuppressorPluginAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    if (auto state = apvts_.copyState(); auto xml = state.createXml()) {
        copyXmlToBinary(*xml, destData);
    }
}

void HumSuppressorPluginAudioProcessor::setStateInformation(const void* data,
                                                            int sizeInBytes) {
    if (auto xml = getXmlFromBinary(data, sizeInBytes)) {
        apvts_.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new HumSuppressorPluginAudioProcessor();
}
