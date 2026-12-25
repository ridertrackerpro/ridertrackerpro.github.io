cmake_minimum_required(VERSION 3.22)

project(CarbonePoly VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE 8 (cartella "juce" accanto a questo file, oppure: git clone --branch 8.0.6 https://github.com/juce-framework/JUCE juce)
add_subdirectory(juce)

juce_add_plugin(CarbonePoly
    COMPANY_NAME "Marco Carbone"
    BUNDLE_ID com.marcocarbone.carbonepoly
    PRODUCT_NAME "PolyCarbon"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icon_big.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icon_small.png"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    PLUGIN_MANUFACTURER_CODE McCb
    PLUGIN_CODE CpPl
    FORMATS VST3 Standalone
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(CarbonePoly PRIVATE
    Source/Engine.h
    Source/Cables.h
    Source/Macro.h
    Source/MidiMonitor.h
    Source/ParamList.h
    Source/Chords.h
    Source/Arp.h
    Source/Sequencer.h
    Source/FreeSeq.h
    Source/LedOut.h
    Source/MidiOut.h
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp)

target_compile_definitions(CarbonePoly PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(CarbonePoly
    PRIVATE
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Test offline (console, senza scheda audio): ./CarbonePolyTest
juce_add_console_app(CarbonePolyTest PRODUCT_NAME "CarbonePolyTest")

target_sources(CarbonePolyTest PRIVATE
    Tests/RenderTest.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(CarbonePolyTest PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)

if (MSVC)
    # stack grande: su Windows (1 MB di default) il test va in stack overflow
    target_link_options(CarbonePolyTest PRIVATE /STACK:67108864)
endif()

target_link_libraries(CarbonePolyTest
    PRIVATE
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_gui_basics
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# Texture del legno (ritagliate dalla grafica di riferimento)
juce_add_binary_data(CarboneAssets SOURCES
    Assets/cheekL.jpg
    Assets/cheekR.jpg
    Assets/woodBottom.jpg)
target_link_libraries(CarbonePoly PRIVATE CarboneAssets)
target_link_libraries(CarbonePolyTest PRIVATE CarboneAssets)
