cmake_minimum_required(VERSION 3.22)
project(VelvetReverb VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE 8.0.15, descargado en el build (licencia JUCE: Starter gratis para un plugin gratuito)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.15 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(VelvetReverb
    COMPANY_NAME "Esty"
    PLUGIN_MANUFACTURER_CODE Esty
    PLUGIN_CODE Vlvt
    FORMATS VST3
    PRODUCT_NAME "VELVET"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Reverb)

target_sources(VelvetReverb PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

# Letra Saira Semi Condensed (licencia SIL OFL, ver Resources/fonts/OFL.txt)
juce_add_binary_data(VelvetAssets SOURCES
    Resources/fonts/SairaSemiCondensed-Light.ttf
    Resources/fonts/SairaSemiCondensed-Regular.ttf
    Resources/fonts/SairaSemiCondensed-Medium.ttf
    Resources/fonts/SairaSemiCondensed-SemiBold.ttf)
if(MSVC)
    target_compile_options(VelvetReverb PRIVATE /utf-8)
endif()
target_compile_definitions(VelvetReverb PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(VelvetReverb PRIVATE VelvetAssets juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Prueba visual: captura la interfaz sin anfitrion (no se distribuye)
option(VELVET_SNAPSHOT "Construir la prueba de capturas de la interfaz" OFF)
if(VELVET_SNAPSHOT)
    juce_add_console_app(velvet_snapshot PRODUCT_NAME "velvet_snapshot")
    target_sources(velvet_snapshot PRIVATE tests/snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(velvet_snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="VELVET")
    target_link_libraries(velvet_snapshot PRIVATE VelvetAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
if(VELVET_SNAPSHOT)
    juce_add_console_app(velvet_params PRODUCT_NAME "velvet_params")
    target_sources(velvet_params PRIVATE tests/params_test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(velvet_params PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JucePlugin_Name="VELVET")
    target_link_libraries(velvet_params PRIVATE VelvetAssets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
