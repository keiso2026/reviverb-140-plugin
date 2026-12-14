cmake_minimum_required(VERSION 3.22)

# Minimum macOS version: 10.13 (High Sierra) on Intel.
# The arm64 (Apple Silicon) slice automatically gets 11.0 as its minimum.
# This must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")

project(SimplePlate VERSION 1.1.0)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.10
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SimplePlate
    COMPANY_NAME            "keiso"
    COMPANY_COPYRIGHT       "Copyright (c) 2026 keiso"
    BUNDLE_ID               "com.keiso.simpleplate"
    PLUGIN_MANUFACTURER_CODE Keis
    PLUGIN_CODE             SPlt
    FORMATS                 VST3 AU Standalone
    PRODUCT_NAME            "ReviVerb 140"
    DESCRIPTION             "Vintage plate reverb (Dattorro-type algorithm)"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES         Fx Reverb
    AU_MAIN_TYPE            kAudioUnitType_Effect
)

juce_generate_juce_header(SimplePlate)

target_sources(SimplePlate PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(SimplePlate PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(SimplePlate
    PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Optional headless DSP test harness (not part of the shipped plugin build;
# the GitHub workflow does not enable it).
option(SIMPLE_PLATE_BUILD_TESTS "Build the ReviVerb 140 DSP test harness" OFF)
if(SIMPLE_PLATE_BUILD_TESTS)
    juce_add_console_app(SimplePlateTest PRODUCT_NAME "SimplePlateTest" VERSION 1.1.0)
    juce_generate_juce_header(SimplePlateTest)
    target_sources(SimplePlateTest PRIVATE
        Test/TestMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(SimplePlateTest PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_MODAL_LOOPS_PERMITTED=1
        JucePlugin_Name="ReviVerb 140"
        JucePlugin_Desc="Plate reverb"
        JucePlugin_Manufacturer="keiso"
        JucePlugin_ManufacturerCode=0x4b656973
        JucePlugin_PluginCode=0x53506c74
        JucePlugin_VersionString="1.1.0")
    target_link_libraries(SimplePlateTest
        PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

# UI capture tool (Linux local check): renders the editor without a
# window frame to ui-capture.png in the project folder. Build with
# -DSIMPLE_PLATE_BUILD_CAPTURE=ON and run from the project folder.
option(SIMPLE_PLATE_BUILD_CAPTURE "Build the UI capture tool" OFF)
if(SIMPLE_PLATE_BUILD_CAPTURE)
    juce_add_console_app(SimplePlateCapture PRODUCT_NAME "SimplePlateCapture" VERSION 1.1.0)
    juce_generate_juce_header(SimplePlateCapture)
    target_sources(SimplePlateCapture PRIVATE
        Tools/CaptureMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(SimplePlateCapture PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JucePlugin_Name="ReviVerb 140"
        JucePlugin_Desc="Plate reverb"
        JucePlugin_Manufacturer="keiso"
        JucePlugin_ManufacturerCode=0x4b656973
        JucePlugin_PluginCode=0x53506c74
        JucePlugin_VersionString="1.1.0")
    target_link_libraries(SimplePlateCapture
        PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_dsp juce::juce_gui_basics
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
