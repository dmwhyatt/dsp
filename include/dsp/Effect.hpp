#pragma once

#include "dsp/AudioBuffer.hpp"
#include "dsp/ProcessSpec.hpp"

namespace dsp {

/// Base class for a single audio effect (one input bus, one output bus).
///
/// Subclasses implement onPrepare / onReset / onProcess. The public methods
/// store the current ProcessSpec and are what a plugin wrapper (e.g. JUCE
/// processBlock) should call. Keep DSP logic here; keep host APIs in wrappers.
class Effect {
public:
    virtual ~Effect() = default;

    /// Called when sample rate, block size, or channel count changes.
    void prepare(const ProcessSpec& spec) {
        spec_ = spec;
        onPrepare(spec);
    }

    /// Clear delay lines, envelopes, filter state, etc.
    void reset() { onReset(); }

    /// Process one block in place. Input and output share the same buffer.
    void process(AudioBuffer& buffer) { onProcess(buffer); }

    const ProcessSpec& spec() const { return spec_; }

    /// Reported latency in samples (default: none). Override for lookahead effects.
    virtual int latencySamples() const { return 0; }

protected:
    virtual void onPrepare(const ProcessSpec& spec) = 0;
    virtual void onReset() = 0;
    virtual void onProcess(AudioBuffer& buffer) = 0;

    ProcessSpec spec_{};
};

}  // namespace dsp
