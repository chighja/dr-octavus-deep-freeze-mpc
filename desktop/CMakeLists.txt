cmake_minimum_required(VERSION 3.22)
project(DrOctavusDeepFreeze VERSION 1.1.0)
option(COPY_AFTER_BUILD "Copy the built plugin into the system plugin folders (macOS)" ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")

# JUCE: use a local checkout with -DJUCE_DIR=/path/to/JUCE, otherwise download it.
if(JUCE_DIR)
  add_subdirectory(${JUCE_DIR} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.8 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
  set(FORMATS AU VST3)
elseif(WIN32)
  set(FORMATS VST3)
else()
  set(FORMATS VST3)
endif()

juce_add_plugin(DrOctavusDeepFreeze
  COMPANY_NAME "BIG1990"
  PLUGIN_MANUFACTURER_CODE Bg19
  PLUGIN_CODE BOct
  BUNDLE_ID com.big1990.droctavusdeepfreeze
  FORMATS ${FORMATS}
  PRODUCT_NAME "Dr Octavus Deep Freeze"
  PLUGIN_NAME "Dr. Octavus Deep Freeze"
  DESCRIPTION "Polyphonic octave generator with Deep Freeze"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
  AU_MAIN_TYPE kAudioUnitType_Effect
  VST3_CATEGORIES Fx Pitch\ Shift
  COPY_PLUGIN_AFTER_BUILD ${COPY_AFTER_BUILD})

target_sources(DrOctavusDeepFreeze PRIVATE src/PluginProcessor.cpp src/PluginEditor.cpp)
target_include_directories(DrOctavusDeepFreeze PRIVATE src ${CMAKE_CURRENT_SOURCE_DIR}/../plugin/src)
target_compile_definitions(DrOctavusDeepFreeze PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
target_link_libraries(DrOctavusDeepFreeze PRIVATE
  juce::juce_audio_utils juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
