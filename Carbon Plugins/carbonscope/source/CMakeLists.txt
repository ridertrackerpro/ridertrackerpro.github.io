cmake_minimum_required(VERSION 3.22)
project(CarbonScope VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: se passi -DJUCE_DIR=<cartella JUCE> usa quella, altrimenti la scarica da GitHub (8.0.10).
set(JUCE_DIR "" CACHE PATH "Cartella sorgente di JUCE (opzionale)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.10
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(CarbonScopeData SOURCES
    Resources/panel_clean.png
    Resources/knob_line.png
    Resources/knob_mic.png
    Resources/knob_att.png
    Resources/knob_sel.png)

juce_add_plugin(CarbonScope
    COMPANY_NAME "Carbon"
    PLUGIN_MANUFACTURER_CODE Carb
    PLUGIN_CODE CbSc
    FORMATS VST3 Standalone
    PRODUCT_NAME "CarbonScope"
    VST3_CATEGORIES Fx Analyzer
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(CarbonScope PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(CarbonScope PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(CarbonScope
    PRIVATE
        CarbonScopeData
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# --- strumenti di verifica (non fanno parte del plugin, si compilano solo se richiesti) ---
add_executable(CarbonScopeEngineTest EXCLUDE_FROM_ALL tests/engine_test.cpp)
target_include_directories(CarbonScopeEngineTest PRIVATE Source/Engine)

juce_add_console_app(CarbonScopeSnapshot PRODUCT_NAME "CarbonScopeSnapshot")
set_target_properties(CarbonScopeSnapshot PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_sources(CarbonScopeSnapshot PRIVATE
    tests/SnapshotMain.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(CarbonScopeSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
target_link_libraries(CarbonScopeSnapshot PRIVATE CarbonScopeData juce::juce_audio_utils
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
