cmake_minimum_required(VERSION 3.22)
project(CockVoice VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)

if(NOT DEFINED JUCE_PATH)
    set(JUCE_PATH "${CMAKE_SOURCE_DIR}/../JUCE")
endif()
add_subdirectory(${JUCE_PATH} JUCE EXCLUDE_FROM_ALL)

juce_add_plugin(CockVoice
    PLUGIN_MANUFACTURER_CODE Ystu
    PLUGIN_CODE             Cvvs
    FORMATS                 VST3
    PRODUCT_NAME            "CockVoice"
    COMPANY_NAME            "Cockamps Audio"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(CockVoice)

juce_add_binary_data(CockVoiceData
    SOURCES Source/CockVoiceBG.png
)
set_target_properties(CockVoiceData PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(CockVoice PRIVATE
    Source/PluginEntry.cpp
    Source/VoiceEngine.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(CockVoice PUBLIC
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

if(UNIX AND NOT APPLE)
    target_compile_options(CockVoice PRIVATE -fvisibility=hidden)
endif()

if(WIN32)
    target_compile_definitions(CockVoice PUBLIC NOMINMAX)
endif()

target_link_libraries(CockVoice PRIVATE
    CockVoiceData
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_basics
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
