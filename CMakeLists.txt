cmake_minimum_required(VERSION 3.22)
project(DvianceVST3 VERSION 1.2.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

function(add_dviance_plugin TARGET PRODUCT CODE)
    juce_add_plugin(${TARGET}
        COMPANY_NAME "DVIANCE"
        PLUGIN_MANUFACTURER_CODE Dvnc
        PLUGIN_CODE ${CODE}
        FORMATS VST3 Standalone
        PRODUCT_NAME "${PRODUCT}"
        VST3_CATEGORIES Fx
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        COPY_PLUGIN_AFTER_BUILD TRUE)
    target_sources(${TARGET} PRIVATE ${ARGN})
    target_compile_definitions(${TARGET} PUBLIC
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(${TARGET}
        PRIVATE juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endfunction()

add_dviance_plugin(Phoenix "Phoenix" Phnx
    Source/Phoenix.h Source/PluginProcessor.h Source/PluginProcessor.cpp
    Source/PluginEditor.h Source/PluginEditor.cpp)

add_dviance_plugin(AuraExciter "Aura Exciter" Aurx
    Source/AuraExciter/AuraProcessor.cpp)

add_dviance_plugin(LowBloom "Low Bloom" Lbmx
    Source/LowBloom/LowProcessor.cpp)
