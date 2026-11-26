cmake_minimum_required(VERSION 3.22)

# The oldest macOS the binaries run on. Without it they need the build machine's own macOS version.
# It has to be set before project(). Pass -DCMAKE_OSX_DEPLOYMENT_TARGET=... to choose another.
if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version" FORCE)
endif()

project(AncientSynth VERSION 0.4.0 LANGUAGES C CXX)

# Windows: link the Visual C++ runtime into the plugin, so users don't have to install it.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(AncientSynth
    COMPANY_NAME "Ancient Audio"
    COMPANY_WEBSITE "https://audio.ancientbug.com"
    BUNDLE_ID "com.ancientaudio.ancientsynth"
    PLUGIN_MANUFACTURER_CODE AnAu
    PLUGIN_CODE Asyn
    PRODUCT_NAME "Ancient Synth"
    FORMATS VST3 AU Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Instrument" "Synth"
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
)

juce_generate_juce_header(AncientSynth)

target_sources(AncientSynth PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(AncientSynth PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(AncientSynth PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_plugin_client
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# Offline render test: renders every preset through the processor and checks the output.
# Not part of the normal build; run it with: cmake --build build --target AncientSynthTests
juce_add_console_app(AncientSynthTests PRODUCT_NAME "AncientSynthTests")
set_target_properties(AncientSynthTests PROPERTIES EXCLUDE_FROM_ALL TRUE)
juce_generate_juce_header(AncientSynthTests)
target_sources(AncientSynthTests PRIVATE
    Tests/RenderTest.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)
target_compile_definitions(AncientSynthTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1
    JUCE_MODAL_LOOPS_PERMITTED=1   # the snapshot tool runs the message loop for a moment, so the tree can lay itself out
)
target_link_libraries(AncientSynthTests PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
)
