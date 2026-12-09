cmake_minimum_required(VERSION 3.22)
project(Perreo2KSynth VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Perreo2KSynth
    COMPANY_NAME "CustomStudio"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Cstm
    PLUGIN_CODE P2ks
    FORMATS VST3
    PRODUCT_NAME "Perreo 2K Synth"
)

juce_generate_juce_header(Perreo2KSynth)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/Source/PluginProcessor.h")
    set(SRC_DIR "Source")
else()
    set(SRC_DIR ".")
endif()

target_sources(Perreo2KSynth PRIVATE
    ${SRC_DIR}/Presets.h
    ${SRC_DIR}/PluginProcessor.h
    ${SRC_DIR}/PluginProcessor.cpp
    ${SRC_DIR}/PluginEditor.h
    ${SRC_DIR}/PluginEditor.cpp
)

target_compile_definitions(Perreo2KSynth PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Perreo2KSynth
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
