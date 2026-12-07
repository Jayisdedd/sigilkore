cmake_minimum_required(VERSION 3.22)
project(Sigilkore VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

option(SIGIL_COPY "Copy plugin into system VST3 folder after build" ON)

juce_add_plugin(Sigilkore
    COMPANY_NAME "Sigil"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD ${SIGIL_COPY}
    PLUGIN_MANUFACTURER_CODE Sigl
    PLUGIN_CODE Sgkr
    FORMATS VST3 Standalone
    PRODUCT_NAME "Sigilkore")

target_sources(Sigilkore PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Sigilkore PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(Sigilkore
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
