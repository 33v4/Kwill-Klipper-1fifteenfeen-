cmake_minimum_required(VERSION 3.22)

# Link the Visual C++ runtime statically so the plugin has no "missing VCRUNTIME140.dll" problems.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(KwilmKlipper VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Pull JUCE in automatically (nothing to install locally).
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.14
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(KwilmKlipper
    COMPANY_NAME                Kwilm
    PRODUCT_NAME                "Kwilm Klipper"
    PLUGIN_MANUFACTURER_CODE    Kwlm
    PLUGIN_CODE                 Kklp
    FORMATS                     VST3
    VST3_CATEGORIES             Fx Distortion
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
)

target_sources(KwilmKlipper PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/UI.h
    Source/Presets.h
    Source/KlipperDSP.h
)

target_include_directories(KwilmKlipper PRIVATE Source)

target_compile_definitions(KwilmKlipper PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(KwilmKlipper
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
)
