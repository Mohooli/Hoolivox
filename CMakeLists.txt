cmake_minimum_required(VERSION 3.22)
project(HooliVox VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Use a local JUCE checkout if present, otherwise download it automatically.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(NOT DEFINED HOOLIVOX_FORMATS)
    set(HOOLIVOX_FORMATS VST3 Standalone)
endif()

juce_add_plugin(HooliVox
    COMPANY_NAME "HooliVox Audio"
    BUNDLE_ID com.hoolivox.hoolivox
    PLUGIN_MANUFACTURER_CODE Hlvx
    PLUGIN_CODE Hlv1
    FORMATS ${HOOLIVOX_FORMATS}
    PRODUCT_NAME "HooliVox"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Dynamics EQ Reverb)

target_sources(HooliVox PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(HooliVox PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(HooliVox
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Optional offline test harness (not needed to use the plugin)
option(HOOLIVOX_TESTS "Build offline test app" OFF)
if(HOOLIVOX_TESTS)
    juce_add_console_app(HooliVoxTest PRODUCT_NAME "HooliVoxTest")
    target_sources(HooliVoxTest PRIVATE Tests/main.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(HooliVoxTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(HooliVoxTest PRIVATE juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags)
endif()
