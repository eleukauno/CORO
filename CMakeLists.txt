cmake_minimum_required(VERSION 3.22)

project(CORO VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "macOS minimo")

# JUCE se descarga solo (para usar una copia local: -DFETCHCONTENT_SOURCE_DIR_JUCE=/ruta/a/JUCE)
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(CORO_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND CORO_FORMATS AU)
endif()

juce_add_plugin(Coro
    PRODUCT_NAME "CORO"
    COMPANY_NAME "eleukauno"
    BUNDLE_ID "com.eleukauno.coro"
    PLUGIN_MANUFACTURER_CODE Eleu
    PLUGIN_CODE Cor1
    FORMATS ${CORO_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Pitch Reverb
    AU_MAIN_TYPE kAudioUnitType_Effect
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "CORO necesita el microfono en modo Standalone")

target_sources(Coro PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Coro PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Coro
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Test interno (no hace falta para usar el plugin)
option(CORO_BUILD_TESTS "Compilar test del plugin" OFF)
if(CORO_BUILD_TESTS)
    juce_add_console_app(CoroTest PRODUCT_NAME "CoroTest")
    target_sources(CoroTest PRIVATE tests/plugin_test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(CoroTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="CORO" JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(CoroTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_gui_basics juce::juce_audio_formats)
endif()
