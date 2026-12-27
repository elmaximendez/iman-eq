cmake_minimum_required(VERSION 3.22)
project(Iman VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(IMAN_PRUEBAS "Compilar las pruebas del plugin" OFF)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE GIT_TAG 8.0.18-security GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(ImanDatos NAMESPACE datos SOURCES fuentes/ArchivoTitulo.ttf fuentes/ArchivoTexto.ttf fuentes/ArchivoNumero.ttf)
juce_add_plugin(Iman
    PRODUCT_NAME "Iman" COMPANY_NAME "Phone Studio" BUNDLE_ID com.phonestudio.iman
    PLUGIN_MANUFACTURER_CODE Phne PLUGIN_CODE Iman
    FORMATS VST3 Standalone VST3_CATEGORIES Fx EQ
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE)
target_sources(Iman PRIVATE Processor.cpp Editor.cpp Metal.cpp Licencia.cpp)
target_include_directories(Iman PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../motor)
target_compile_definitions(Iman PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=$<PLATFORM_ID:Linux> JUCE_LOAD_CURL_SYMBOLS_LAZILY=1 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_MODAL_LOOPS_PERMITTED=0)
if(MSVC)
    target_compile_options(Iman PUBLIC /utf-8)
endif()
target_link_libraries(Iman
    PRIVATE ImanDatos juce::juce_audio_utils juce::juce_cryptography juce::juce_dsp juce::juce_opengl
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

if(IMAN_PRUEBAS)
    juce_add_gui_app(ImanPruebas PRODUCT_NAME "ImanPruebas")
    target_sources(ImanPruebas PRIVATE pruebas.cpp)
    target_link_libraries(ImanPruebas PRIVATE Iman ImanDatos juce::juce_audio_utils juce::juce_dsp juce::juce_opengl)
endif()
