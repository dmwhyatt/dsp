if(APPLE)
    enable_language(OBJCXX)
endif()

juce_add_gui_app(DspHandControl
    COMPANY_NAME "DavidWhyatt"
    BUNDLE_ID com.davidwhyatt.dsphandcontrol
    CAMERA_PERMISSION_ENABLED TRUE
    CAMERA_PERMISSION_TEXT "DspHandControl uses the camera to track your hand position for MIDI control."
    PRODUCT_NAME "DspHandControl"
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

target_sources(DspHandControl
    PRIVATE
        Main.cpp
        MainComponent.cpp
        MidiCcOutput.cpp)

if(APPLE)
    target_sources(DspHandControl PRIVATE HandTracker.mm)
    set_source_files_properties(HandTracker.mm PROPERTIES
        COMPILE_FLAGS "-fobjc-arc")
    target_link_libraries(DspHandControl
        PRIVATE
            "-framework Vision"
            "-framework CoreGraphics"
            "-framework Foundation")
    target_compile_options(DspHandControl PRIVATE -mmacosx-version-min=11.0)
    target_link_options(DspHandControl PRIVATE -mmacosx-version-min=11.0)
else()
    target_sources(DspHandControl PRIVATE HandTrackerStub.cpp)
endif()

target_include_directories(DspHandControl PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

target_compile_features(DspHandControl PRIVATE cxx_std_17)

target_compile_definitions(DspHandControl
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_CAMERA=1
        JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:DspHandControl,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:DspHandControl,JUCE_VERSION>")

if(APPLE)
    set_target_properties(DspHandControl PROPERTIES
        MACOSX_DEPLOYMENT_TARGET "11.0"
        XCODE_ATTRIBUTE_MACOSX_DEPLOYMENT_TARGET "11.0")
endif()

target_link_libraries(DspHandControl
    PRIVATE
        juce::juce_audio_utils
        juce::juce_gui_extra
        juce::juce_video
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
