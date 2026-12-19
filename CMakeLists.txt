cmake_minimum_required(VERSION 3.22)
project(RE_TUNE VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# Two separately installable VST3 products, sharing the same source and DSP core.
# Instrument-specific DSP profiles will be tuned independently after candidate
# pitch-shifter validation; neither product is treated as production-ready yet.
juce_add_plugin(RE_TUNE_GUITAR
  COMPANY_NAME "Under Music Audio"
  BUNDLE_ID "com.undermusicaudio.retuneguitar"
  PLUGIN_MANUFACTURER_CODE UMPl
  PLUGIN_CODE ReGt
  FORMATS VST3
  PRODUCT_NAME "RE-TUNE GUITAR"
  DESCRIPTION "Clean-input pitch transposer for electric guitar"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_plugin(RE_TUNE_BASS
  COMPANY_NAME "Under Music Audio"
  BUNDLE_ID "com.undermusicaudio.retunebass"
  PLUGIN_MANUFACTURER_CODE UMPl
  PLUGIN_CODE ReBs
  FORMATS VST3
  PRODUCT_NAME "RE-TUNE BASS"
  DESCRIPTION "Clean-input pitch transposer for electric bass"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

function(configure_retune_target target)
  juce_generate_juce_header(${target})
  target_sources(${target} PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)
  target_compile_definitions(${target} PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(${target} PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
endfunction()

configure_retune_target(RE_TUNE_GUITAR)
configure_retune_target(RE_TUNE_BASS)
target_compile_definitions(RE_TUNE_BASS PUBLIC RETUNE_BASS_PROFILE=1)
