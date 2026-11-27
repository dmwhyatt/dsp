juce_add_plugin(DspHumSuppress
    COMPANY_NAME "DavidWhyatt"
    BUNDLE_ID com.davidwhyatt.dsphumsuppress
    PLUGIN_MANUFACTURER_CODE Dwhy
    PLUGIN_CODE HumS
    FORMATS AU VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PRODUCT_NAME "DspHumSuppress")

target_sources(DspHumSuppress
    PRIVATE
        PluginProcessor.cpp
        PluginEditor.cpp)

target_compile_definitions(DspHumSuppress
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(DspHumSuppress
    PRIVATE
        dsp
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
