cmake_minimum_required(VERSION 3.22)

# macOS: binario universal. Parte Intel a partir do macOS 10.13 (Ableton Live 10.1+ em Macs antigos e via Rosetta);
# a parte Apple Silicon comeca no macOS 11 por definicao. Precisa vir antes de project().
if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Arquiteturas do macOS" FORCE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "macOS minimo" FORCE)
endif()

project(EpinoxVoidFx VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  add_compile_options(/utf-8)
endif()

option(VOID_BUILD_PLUGIN "Compila o plugin (baixa o JUCE)" ON)
option(VOID_BUILD_CLAP "Compila tambem o formato CLAP (baixa o clap-juce-extensions)" ON)

# ---------------------------------------------------------------- nucleo DSP (sem JUCE) + testes
add_library(void_core INTERFACE)
target_include_directories(void_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

enable_testing()
add_executable(VoidCoreTests tests/CoreTests.cpp)
target_link_libraries(VoidCoreTests PRIVATE void_core)
if(MSVC)
  target_compile_options(VoidCoreTests PRIVATE /W4 /O2)
else()
  target_compile_options(VoidCoreTests PRIVATE -Wall -Wextra -O2)
endif()
add_test(NAME VoidCoreTests COMMAND VoidCoreTests)

if(NOT VOID_BUILD_PLUGIN)
  return()
endif()

# ---------------------------------------------------------------- JUCE (versao fixa)
include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG        8.0.12
  GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

# Janela por software no Windows (Direct2D derruba o Ableton com driver de video antigo)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/EpinoxSoftwareRenderer.cmake)
epinox_force_software_renderer(${juce_SOURCE_DIR})

# ---------------------------------------------------------------- plugin (efeito de audio, estereo + sidechain)
if(APPLE)
  set(VOID_FORMATS VST3 AU Standalone)
else()
  set(VOID_FORMATS VST3 Standalone)
endif()

juce_add_plugin(EpinoxVoidFx
  COMPANY_NAME "EPINOX MUSIC"
  COMPANY_WEBSITE "https://epinoxmusic.com"
  BUNDLE_ID com.epinoxmusic.voidfx
  PLUGIN_MANUFACTURER_CODE Epnx
  PLUGIN_CODE EVfx
  PRODUCT_NAME "EPINOX VOID FX"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Fx Reverb
  AU_MAIN_TYPE kAudioUnitType_MusicEffect
  FORMATS ${VOID_FORMATS})

target_sources(EpinoxVoidFx PRIVATE plugin/PluginProcessor.cpp plugin/PluginEditor.cpp)
juce_add_binary_data(VoidAssets SOURCES assets/epinox-logo.png)
target_include_directories(EpinoxVoidFx PRIVATE plugin)
target_compile_definitions(EpinoxVoidFx PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(EpinoxVoidFx
  PRIVATE void_core VoidAssets juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------- CLAP (clap-juce-extensions, licenca MIT, versao fixa)
if(VOID_BUILD_CLAP)
  FetchContent_Declare(clap_juce_extensions
    GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG        b37119e4ddf7da3cc386370ae51831c6b37c0333
    GIT_SUBMODULES_RECURSE TRUE)
  FetchContent_MakeAvailable(clap_juce_extensions)
  clap_juce_extensions_plugin(TARGET EpinoxVoidFx
    CLAP_ID "com.epinoxmusic.voidfx"
    CLAP_FEATURES audio-effect reverb stereo)
  # verificacao do CLAP: abre o .clap como uma DAW, passa audio e mede a cauda
  add_executable(VoidClapCheck tools/clap_check.cpp)
  target_include_directories(VoidClapCheck PRIVATE ${clap_juce_extensions_SOURCE_DIR}/clap-libs/clap/include)
  if(UNIX)
    target_link_libraries(VoidClapCheck PRIVATE ${CMAKE_DL_LIBS})
  endif()
endif()

# ---------------------------------------------------------------- validacao do plugin (processador + interface, host falso)
juce_add_console_app(VoidPluginCheck PRODUCT_NAME "VoidPluginCheck")
target_sources(VoidPluginCheck PRIVATE plugin/PluginCheck.cpp)
target_include_directories(VoidPluginCheck PRIVATE plugin)
target_compile_definitions(VoidPluginCheck PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(VoidPluginCheck PRIVATE EpinoxVoidFx void_core juce::juce_audio_utils juce::juce_recommended_config_flags)
if(MSVC)
  target_link_options(VoidPluginCheck PRIVATE /STACK:16777216)
endif()
