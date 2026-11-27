#pragma once

#include <array>
#include <memory>
#include <vector>

#include <juce_audio_devices/juce_audio_devices.h>

class MidiCcOutput
{
public:
    static constexpr const char* kPortName = "DspHandControl";

    bool open(const juce::String& portName = kPortName);
    void close();

    bool isOpen() const;
    juce::String portName() const { return portName_; }

    void sendIfChanged(int channelOneBased, int ccNumber, int value);
    void resetCache();

    // Releases any held notes, then starts the given ones. Held notes remember
    // their channel so a later release is correct even if the channel changes.
    void playNotes(int channelOneBased, const std::vector<int>& notes, int velocity);
    void releaseNotes();
    bool hasHeldNotes() const;

private:
    void releaseNotesLocked();

    mutable juce::CriticalSection lock_;
    std::unique_ptr<juce::MidiOutput> output_;
    juce::String portName_;
    std::array<int, 128> lastValueByCc_{};
    std::vector<int> heldNotes_;
    int heldChannel_ = 1;
};
