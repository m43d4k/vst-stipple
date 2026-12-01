cmake_minimum_required(VERSION 3.22)
project(Stipple VERSION 0.1.0 LANGUAGES C CXX)

include(CTest)
include(FetchContent)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(JUCE
    URL https://codeload.github.com/juce-framework/JUCE/tar.gz/refs/tags/9.0.6
    URL_HASH SHA256=103e6c9d5f17f19bc7b5485a890573609d326513aad4db6b045181f4936ef424
    DOWNLOAD_DIR "${CMAKE_BINARY_DIR}/downloads"
    DOWNLOAD_NAME juce-9.0.6.tar.gz
    INACTIVITY_TIMEOUT 30)
FetchContent_MakeAvailable(JUCE)

add_library(StippleEngine STATIC Source/Engine.cpp)
target_include_directories(StippleEngine PUBLIC Source)
target_compile_features(StippleEngine PUBLIC cxx_std_17)
set_target_properties(StippleEngine PROPERTIES POSITION_INDEPENDENT_CODE ON)

juce_add_binary_data(StippleAssets SOURCES Assets/footer-logo.svg)

juce_add_plugin(Stipple
    COMPANY_NAME m43d4k
    BUNDLE_ID io.github.m43d4k.stipple
    PLUGIN_MANUFACTURER_CODE M43d
    PLUGIN_CODE Stpl
    PRODUCT_NAME Stipple
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE)

target_sources(Stipple PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(Stipple PUBLIC
    JUCE_USE_CURL=0
    JUCE_WEB_BROWSER=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Stipple
    PRIVATE StippleEngine StippleAssets juce::juce_audio_processors
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

set(stipple_vst3_bundle "$<TARGET_GENEX_EVAL:Stipple_VST3,$<TARGET_PROPERTY:Stipple_VST3,JUCE_PLUGIN_ARTEFACT_FILE>>")
if(APPLE)
    find_program(STIPPLE_CODESIGN codesign REQUIRED)
    # JUCE writes moduleinfo.json after the initial bundle is signed.
    add_custom_command(TARGET Stipple_VST3 POST_BUILD
        COMMAND "${STIPPLE_CODESIGN}" --force --sign - "${stipple_vst3_bundle}"
        VERBATIM)
endif()

if(BUILD_TESTING)
    add_executable(StippleEngineTests Tests/EngineTests.cpp)
    target_link_libraries(StippleEngineTests PRIVATE StippleEngine)
    add_test(NAME StippleEngine COMMAND StippleEngineTests)

    add_executable(StippleVst3Tests Tests/Vst3Tests.cpp)
    target_include_directories(StippleVst3Tests PRIVATE Source)
    target_compile_definitions(StippleVst3Tests PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_USE_CURL=0)
    target_link_libraries(StippleVst3Tests PRIVATE juce::juce_audio_processors_headless)
    add_dependencies(StippleVst3Tests Stipple_VST3)
    add_test(NAME StippleVST3 COMMAND StippleVst3Tests "${stipple_vst3_bundle}")
endif()
