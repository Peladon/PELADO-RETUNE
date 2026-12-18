cmake_minimum_required(VERSION 3.22)
project(RE_TUNE VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.6
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(RE_TUNE
  COMPANY_NAME "Under Music Plugins"
  BUNDLE_ID "com.undermusicplugins.retune"
  PLUGIN_MANUFACTURER_CODE UMPl
  PLUGIN_CODE ReTu
  FORMATS VST3
  PRODUCT_NAME "RE-TUNE"
  DESCRIPTION "Low-tuning pitch transposer for guitar and bass"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(RE_TUNE)

target_sources(RE_TUNE PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)
target_compile_definitions(RE_TUNE PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(RE_TUNE PRIVATE
  juce::juce_audio_utils
  juce::juce_dsp
  juce::juce_audio_processors
  PUBLIC juce::juce_recommended_config_flags
         juce::juce_recommended_lto_flags
         juce::juce_recommended_warning_flags)
