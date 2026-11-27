juce_add_plugin(DspGain
    COMPANY_NAME "DavidWhyatt"
    BUNDLE_ID com.davidwhyatt.dspgain
    PLUGIN_MANUFACTURER_CODE Dwhy
    PLUGIN_CODE Gain
    FORMATS AU VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PRODUCT_NAME "DspGain")

target_sources(DspGain
    PRIVATE
        PluginProcessor.cpp
        PluginEditor.cpp)

target_compile_definitions(DspGain
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(DspGain
    PRIVATE
        dsp
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

add_subdirectory(gated-reverb)
add_subdirectory(hum-suppress)
add_subdirectory(hand-control)

# DspHarmonizer shelved — sources kept under plugin/harmonizer/ and include/dsp/
