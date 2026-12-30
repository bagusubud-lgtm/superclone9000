cmake_minimum_required(VERSION 3.22)

project(Super9000Clone VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# On macOS M1/Apple Silicon, default to native arm64 (override with "arm64;x86_64" for Universal)
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "Build architectures for macOS" FORCE)
endif()

include(FetchContent)

# Automatically fetch JUCE 8.0.4 (no manual SDK install required)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Super9000Clone
    COMPANY_NAME                "CustomDSP"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    Cdsp
    PLUGIN_CODE                 S9kC
    FORMATS                     VST3 AU Standalone
    PRODUCT_NAME                "Super 9000 Channel"
    VST3_CATEGORIES             "Fx" "EQ" "Dynamics"
)

juce_generate_juce_header(Super9000Clone)

target_sources(Super9000Clone
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
        Source/DSP/PreampVHD.h
        Source/DSP/Filters9000.h
        Source/DSP/EQ9000.h
        Source/DSP/Dynamics9000.h
)

target_compile_definitions(Super9000Clone
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Super9000Clone
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
