cmake_minimum_required(VERSION 3.22)
project(DietcokeDG VERSION 1.10.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(DgFonts SOURCES
    Resources/fonts/Inter-Light.otf
    Resources/fonts/Inter-Regular.otf
    Resources/fonts/Inter-Medium.otf
    Resources/fonts/Inter-SemiBold.otf
    Resources/fonts/Outfit-Regular.ttf
    Resources/fonts/Outfit-Medium.ttf
    Resources/fonts/Outfit-SemiBold.ttf)

# Le code fabricant Dvnc est conservé : le changer ferait disparaître les plugins des sessions existantes.
function(add_dviance_plugin TARGET PRODUCT CODE)
    juce_add_plugin(${TARGET}
        COMPANY_NAME "Dietcoke audio"
        BUNDLE_ID "com.DVIANCE.${TARGET}"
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
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
    if(MSVC)
        target_compile_options(${TARGET} PRIVATE /utf-8)
    endif()
    target_link_libraries(${TARGET}
        PRIVATE DgFonts juce::juce_audio_utils juce::juce_dsp
        PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endfunction()

add_dviance_plugin(Phoenix "Phoenix" Phnx
    Source/Phoenix.h Source/PluginProcessor.h Source/PluginProcessor.cpp)

add_dviance_plugin(PhoenixII "Phoenix II" Phn2
    Source/PhoenixII/Phoenix2Processor.cpp)

add_dviance_plugin(AuraExciter "Aura Exciter" Aurx
    Source/AuraExciter/AuraProcessor.cpp)

add_dviance_plugin(LowBloom "Low Bloom" Lbmx
    Source/LowBloom/LowProcessor.cpp)

option(DG_TESTS "Outils de test hors ligne (captures de l'interface)" OFF)
if(DG_TESTS)
    foreach(P Phoenix PhoenixII AuraExciter LowBloom)
        juce_add_console_app(${P}Snapshot PRODUCT_NAME "${P}Snapshot")
        target_sources(${P}Snapshot PRIVATE tests/snapshot.cpp)
        target_compile_definitions(${P}Snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
        target_link_libraries(${P}Snapshot PRIVATE ${P} DgFonts juce::juce_audio_utils juce::juce_dsp)
    endforeach()
endif()
