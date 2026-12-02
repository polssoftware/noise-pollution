cmake_minimum_required(VERSION 3.22)
project(NoisePollution VERSION 1.0.0 LANGUAGES C CXX)
set(JUCE_DIR "" CACHE PATH "Path to JUCE source")
if(JUCE_DIR)
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/juce")
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.12 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()
juce_add_plugin(NoisePollution COMPANY_NAME "polS Software"
    BUNDLE_ID software.pols.noisepollution PLUGIN_MANUFACTURER_CODE PolS PLUGIN_CODE NsPl
    FORMATS VST3 PRODUCT_NAME "Noise Pollution" IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE VST3_CATEGORIES Instrument Synth)
target_sources(NoisePollution PRIVATE Plugin.cpp)
target_compile_features(NoisePollution PRIVATE cxx_std_17)
target_compile_definitions(NoisePollution PRIVATE JUCE_USE_MP3AUDIOFORMAT=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(NoisePollution PRIVATE juce::juce_audio_utils
    juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)



