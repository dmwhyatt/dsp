#include "PluginProcessor.h"

#include "PluginEditor.h"

namespace {
constexpr const char* kMixParamId = "mix";
constexpr const char* kDecayParamId = "decay";
constexpr const char* kThresholdParamId = "threshold";
constexpr const char* kDriveParamId = "drive";
constexpr const char* kGateReleaseParamId = "gateRelease";
constexpr const char* kToneParamId = "tone";
}  // namespace

GatedReverbPluginAudioProcessor::GatedReverbPluginAudioProcessor()
    : AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true))
    , apvts_(*this, nullptr, "Parameters", createParameterLayout()) {}

const juce::String GatedReverbPluginAudioProcessor::getName() const {
    return JucePlugin_Name;
}

juce::AudioProcessorValueTreeState::ParameterLayout
GatedReverbPluginAudioProcessor::createParameterLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kMixParamId, 1},
        "Mix",
        juce::NormalisableRange<float>{0.0f, 1.0f, 0.01f},
        0.22f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kDecayParamId, 1},
        "Size",
        juce::NormalisableRange<float>{0.2f, 6.0f, 0.01f, 0.5f},
        2.5f,
        "s"));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kThresholdParamId, 1},
        "Gate",
        juce::NormalisableRange<float>{-60.0f, 0.0f, 0.1f},
        -26.0f,
        "dB"));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kDriveParamId, 1},
        "Drive",
        juce::NormalisableRange<float>{0.0f, 1.0f, 0.01f},
        0.35f));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kGateReleaseParamId, 1},
        "Chop",
        juce::NormalisableRange<float>{0.001f, 0.2f, 0.001f, 0.4f},
        0.012f,
        "s"));

    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{kToneParamId, 1},
        "Tone",
        juce::NormalisableRange<float>{0.0f, 1.0f, 0.01f},
        0.55f));

    return layout;
}

bool GatedReverbPluginAudioProcessor::isBusesLayoutSupported(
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

void GatedReverbPluginAudioProcessor::prepareToPlay(double sampleRate,
                                                      int samplesPerBlock) {
    dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maxBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();
    effect_.prepare(spec);
}

void GatedReverbPluginAudioProcessor::releaseResources() {
    effect_.reset();
}

void GatedReverbPluginAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                                     juce::MidiBuffer& /*midiMessages*/) {
    juce::ScopedNoDenormals noDenormals;

    const auto totalNumInputChannels = getTotalNumInputChannels();
    const auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto channel = totalNumInputChannels; channel < totalNumOutputChannels; ++channel) {
        buffer.clear(channel, 0, buffer.getNumSamples());
    }

    if (auto* mix = apvts_.getRawParameterValue(kMixParamId)) {
        effect_.setMix(mix->load());
    }
    if (auto* decay = apvts_.getRawParameterValue(kDecayParamId)) {
        effect_.setDecaySeconds(decay->load());
    }
    if (auto* threshold = apvts_.getRawParameterValue(kThresholdParamId)) {
        effect_.setThresholdDecibels(threshold->load());
    }
    if (auto* drive = apvts_.getRawParameterValue(kDriveParamId)) {
        effect_.setDrive(drive->load());
    }
    if (auto* gateRelease = apvts_.getRawParameterValue(kGateReleaseParamId)) {
        effect_.setGateReleaseSeconds(gateRelease->load());
    }
    if (auto* tone = apvts_.getRawParameterValue(kToneParamId)) {
        effect_.setTone(tone->load());
    }

    const auto numChannels = buffer.getNumChannels();
    const auto numSamples = buffer.getNumSamples();

    for (int channel = 0; channel < numChannels; ++channel) {
        channelPointers_[static_cast<size_t>(channel)] = buffer.getWritePointer(channel);
    }

    dsp::AudioBuffer dspBuffer(channelPointers_.data(), numChannels, numSamples);
    effect_.process(dspBuffer);
}

double GatedReverbPluginAudioProcessor::getTailLengthSeconds() const {
    if (auto* decay = apvts_.getRawParameterValue(kDecayParamId)) {
        return static_cast<double>(decay->load());
    }
    return 2.5;
}

juce::AudioProcessorEditor* GatedReverbPluginAudioProcessor::createEditor() {
    return new GatedReverbPluginAudioProcessorEditor(*this);
}

void GatedReverbPluginAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    if (auto state = apvts_.copyState(); auto xml = state.createXml()) {
        copyXmlToBinary(*xml, destData);
    }
}

void GatedReverbPluginAudioProcessor::setStateInformation(const void* data,
                                                            int sizeInBytes) {
    if (auto xml = getXmlFromBinary(data, sizeInBytes)) {
        apvts_.replaceState(juce::ValueTree::fromXml(*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new GatedReverbPluginAudioProcessor();
}
