cmake_minimum_required(VERSION 3.22)

project(STOMIX VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# JUCE 8 is fetched at configure time so the repository stays self-contained.
set(JUCE_TAG "8.0.4" CACHE STRING "JUCE release tag used by STOMIX")

include(FetchContent)
FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        ${JUCE_TAG}
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(juce)

juce_add_plugin(STOMIX
    COMPANY_NAME                "horacio-lrn"
    COMPANY_WEBSITE             "https://github.com/horacio-lrn/Stomix"
    PLUGIN_MANUFACTURER_CODE    Hlrn
    PLUGIN_CODE                 Stmx
    PRODUCT_NAME                "STOMIX Alpha"
    VERSION                     ${PROJECT_VERSION}
    FORMATS                     VST3
    IS_SYNTH                    FALSE
    IS_MIDI_EFFECT              FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx
)

target_sources(STOMIX PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp
)

target_include_directories(STOMIX PRIVATE Source)

target_compile_definitions(STOMIX PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(STOMIX PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# Headless state round-trip test (run with: ctest -C Release)
enable_testing()

add_executable(STOMIX_StateTest
    Tests/StateRoundTrip.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Presets.cpp
)

target_include_directories(STOMIX_StateTest PRIVATE Source)

target_compile_definitions(STOMIX_StateTest PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(STOMIX_StateTest PRIVATE
    juce::juce_audio_basics
    juce::juce_audio_processors
    juce::juce_audio_utils
    juce::juce_gui_basics
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

add_test(NAME StomixStateRoundTrip COMMAND STOMIX_StateTest)

# Source files are UTF-8; without /utf-8 MSVC reads them as the local code page.
if (MSVC)
    target_compile_options(STOMIX PRIVATE /utf-8)
    target_compile_options(STOMIX_StateTest PRIVATE /utf-8)
endif()
