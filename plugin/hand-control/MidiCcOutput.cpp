#include "MidiCcOutput.h"

bool MidiCcOutput::open(const juce::String& portName)
{
    const juce::ScopedLock sl(lock_);
    output_ = juce::MidiOutput::createNewDevice(portName);
    portName_ = portName;
    lastValueByCc_.fill(-1);
    return output_ != nullptr;
}

void MidiCcOutput::close()
{
    const juce::ScopedLock sl(lock_);
    releaseNotesLocked();
    output_.reset();
    lastValueByCc_.fill(-1);
}

bool MidiCcOutput::isOpen() const
{
    const juce::ScopedLock sl(lock_);
    return output_ != nullptr;
}

void MidiCcOutput::sendIfChanged(int channelOneBased, int ccNumber, int value)
{
    const int channel = juce::jlimit(1, 16, channelOneBased);
    const int cc = juce::jlimit(0, 127, ccNumber);
    const int ccValue = juce::jlimit(0, 127, value);

    const juce::ScopedLock sl(lock_);

    if (output_ == nullptr)
        return;

    if (lastValueByCc_[static_cast<size_t>(cc)] == ccValue)
        return;

    lastValueByCc_[static_cast<size_t>(cc)] = ccValue;
    output_->sendMessageNow(juce::MidiMessage::controllerEvent(channel, cc, ccValue));
}

void MidiCcOutput::resetCache()
{
    const juce::ScopedLock sl(lock_);
    lastValueByCc_.fill(-1);
}

void MidiCcOutput::playNotes(int channelOneBased, const std::vector<int>& notes, int velocity)
{
    const int channel = juce::jlimit(1, 16, channelOneBased);
    const auto noteVelocity = static_cast<juce::uint8>(juce::jlimit(1, 127, velocity));

    const juce::ScopedLock sl(lock_);
    releaseNotesLocked();

    if (output_ == nullptr)
        return;

    heldChannel_ = channel;
    for (const int note : notes)
    {
        if (note < 0 || note > 127)
            continue;

        output_->sendMessageNow(juce::MidiMessage::noteOn(channel, note, noteVelocity));
        heldNotes_.push_back(note);
    }
}

void MidiCcOutput::releaseNotes()
{
    const juce::ScopedLock sl(lock_);
    releaseNotesLocked();
}

bool MidiCcOutput::hasHeldNotes() const
{
    const juce::ScopedLock sl(lock_);
    return !heldNotes_.empty();
}

void MidiCcOutput::releaseNotesLocked()
{
    if (output_ != nullptr)
        for (const int note : heldNotes_)
            output_->sendMessageNow(juce::MidiMessage::noteOff(heldChannel_, note));

    heldNotes_.clear();
}
