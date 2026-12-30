cmake_minimum_required(VERSION 3.22)

# The version is the single source of truth for the plugin's name and IDs (same scheme as Pullup Selecta):
# each major.minor version is its own plugin ("Nodal Selecta 0.9") with its own plugin code and bundle ID,
# so versions install and load side by side. The patch number is for rebuilds of the same version.
# Must come before project() so every target, JUCE included, is built to run on macOS 12 and later.
set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS version")
project(NodalSelecta VERSION 0.10.0 LANGUAGES C CXX)

set(NS_VERSION_SHORT "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
set(NS_PRODUCT_NAME "Nodal Selecta ${NS_VERSION_SHORT}")
set(_ns_digits "0123456789abcdefghijklmnopqrstuvwxyz")
string(SUBSTRING "${_ns_digits}" ${PROJECT_VERSION_MAJOR} 1 _ns_major)
string(SUBSTRING "${_ns_digits}" ${PROJECT_VERSION_MINOR} 1 _ns_minor)
set(NS_PLUGIN_CODE "Nd${_ns_major}${_ns_minor}")
file(WRITE "${CMAKE_BINARY_DIR}/ns_version.txt" "${NS_VERSION_SHORT}")
file(WRITE "${CMAKE_BINARY_DIR}/ns_code.txt" "${NS_PLUGIN_CODE}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(NS_BUILD_PLUGIN "Build the JUCE plugin (needs JUCE)" ON)
option(NS_BUILD_TESTS "Build the engine tests" ON)
option(NS_BUILD_CLAP "Also build a CLAP (downloads clap-juce-extensions)" ON)
set(NS_JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout. Leave empty to download JUCE automatically.")

# The engines shared by the Selecta plugins, pinned to selecta-core 0.1.0. The library is private, so its code never goes
# in this repo: this downloads it with your own GitHub sign-in, or uses the copy you point NS_CORE_DIR at (as CI does).
set(NS_CORE_COMMIT 532e0357a1ce50ebc6ef78f4a29842e42182db03)
set(NS_CORE_DIR "" CACHE PATH "Path to a local selecta-core checkout. Leave empty to download it (needs access).")
if(NS_CORE_DIR)
    add_subdirectory("${NS_CORE_DIR}" selecta-core)
else()
    include(FetchContent)
    FetchContent_Declare(selecta_core
        GIT_REPOSITORY https://github.com/Omnico-Audio/selecta-core.git
        GIT_TAG ${NS_CORE_COMMIT})
    FetchContent_MakeAvailable(selecta_core)
endif()

# ---------------------------------------------------------------------------
# Engine, kit and player: plain C++, no JUCE. Shared by the plugin and the tests.
add_library(ns_core STATIC
    Source/engine/NodalEngine.cpp
    Source/engine/Kit.cpp
    Source/engine/Player.cpp
    Source/engine/Club.cpp
    Source/chopper/core/FrameAnalyzer.cpp
    Source/chopper/core/Segmenter.cpp
    Source/chopper/core/SoundClassifier.cpp
    Source/chopper/core/LevelMatcher.cpp
    Source/chopper/core/ChopperEngine.cpp)
target_include_directories(ns_core PUBLIC Source/engine Source/chopper/core Source)
target_link_libraries(ns_core PUBLIC selecta::core)
set_target_properties(ns_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_definitions(ns_core PUBLIC _USE_MATH_DEFINES)
else()
    target_compile_options(ns_core PRIVATE -Wall -Wextra)
endif()

if(NS_BUILD_TESTS)
    enable_testing()
    add_executable(ns_modules tests/ModuleTests.cpp)
    target_link_libraries(ns_modules PRIVATE ns_core)
    add_test(NAME modules COMMAND ns_modules ${CMAKE_SOURCE_DIR})
    add_executable(ns_equivalence tests/EngineEquivalence.cpp)
    target_link_libraries(ns_equivalence PRIVATE ns_core)
    add_test(NAME engine_matches_prototype COMMAND ns_equivalence ${CMAKE_SOURCE_DIR})
    add_executable(ns_render_check tests/RenderCheck.cpp)
    target_link_libraries(ns_render_check PRIVATE ns_core)
    add_test(NAME presets_play_cleanly COMMAND ns_render_check ${CMAKE_SOURCE_DIR})
    add_executable(chopper_tests tests/chopper/test_engine.cpp)
    target_link_libraries(chopper_tests PRIVATE ns_core)
endif()

# ---------------------------------------------------------------------------
# Plugin
if(NS_BUILD_PLUGIN)
    if(NS_JUCE_DIR)
        add_subdirectory(${NS_JUCE_DIR} JUCE EXCLUDE_FROM_ALL)
    else()
        include(FetchContent)
        FetchContent_Declare(JUCE
            GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
            GIT_TAG 9.0.7
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(JUCE)
    endif()

    selecta_formats(NS_FORMATS) # VST3 and Standalone, plus AU on macOS; Linux is VST3 only, for CI checks

    juce_add_plugin(NodalSelecta
        COMPANY_NAME "Omnico Audio"
        BUNDLE_ID com.omnicoaudio.nodalselecta.v${PROJECT_VERSION_MAJOR}-${PROJECT_VERSION_MINOR}
        VERSION ${PROJECT_VERSION}
        DESCRIPTION "Stochastic minimal drum sequencer"
        PLUGIN_MANUFACTURER_CODE Omni
        PLUGIN_CODE ${NS_PLUGIN_CODE}
        FORMATS ${NS_FORMATS}
        PRODUCT_NAME "${NS_PRODUCT_NAME}"
        PLUGIN_NAME "${NS_PRODUCT_NAME}"
        IS_SYNTH TRUE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT TRUE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS TRUE
        COPY_PLUGIN_AFTER_BUILD TRUE
        VST3_CATEGORIES Instrument Drum)

    juce_add_binary_data(ns_data SOURCES presets/presets.json Resources/logo.png)

    target_sources(NodalSelecta PRIVATE
        Source/plugin/PluginProcessor.cpp
        Source/plugin/PluginEditor.cpp
        Source/plugin/Shared.cpp
        Source/plugin/Panels.cpp
        Source/chopper/juce/ChopperSession.cpp)
    target_include_directories(NodalSelecta PRIVATE Source/chopper Source/plugin)
    selecta_add_juce_layer(NodalSelecta)
    if(NS_BUILD_CLAP)
        selecta_add_clap(NodalSelecta "com.omnicoaudio.nodalselecta.v${PROJECT_VERSION_MAJOR}-${PROJECT_VERSION_MINOR}")
    endif()

    target_compile_definitions(NodalSelecta PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_MODAL_LOOPS_PERMITTED=1) # only so the tests and snapshot tool can run a message loop; the plugin never opens a modal loop
    if(UNIX AND NOT APPLE)
        target_compile_definitions(NodalSelecta PUBLIC JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0 JUCE_USE_XRENDER=0)
    endif()

    target_link_libraries(NodalSelecta
        PRIVATE
            ns_core
            ns_data
            juce::juce_audio_utils
            juce::juce_audio_formats
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()

if(NS_BUILD_PLUGIN AND NS_BUILD_TESTS)
    add_executable(ns_plugin_tests tests/PluginTests.cpp)
    target_include_directories(ns_plugin_tests PRIVATE $<TARGET_PROPERTY:NodalSelecta,INCLUDE_DIRECTORIES>)
    target_compile_definitions(ns_plugin_tests PRIVATE $<TARGET_PROPERTY:NodalSelecta,COMPILE_DEFINITIONS>)
    target_link_libraries(ns_plugin_tests PRIVATE NodalSelecta)
    add_test(NAME plugin COMMAND ns_plugin_tests ${CMAKE_SOURCE_DIR}/tests/reference)
    # Every preset still plays the notes Nodal 0.9 played
    add_executable(ns_unchanged tests/Unchanged.cpp)
    target_include_directories(ns_unchanged PRIVATE $<TARGET_PROPERTY:NodalSelecta,INCLUDE_DIRECTORIES>)
    target_compile_definitions(ns_unchanged PRIVATE $<TARGET_PROPERTY:NodalSelecta,COMPILE_DEFINITIONS>)
    target_link_libraries(ns_unchanged PRIVATE NodalSelecta)
    add_test(NAME plays_like_0_9 COMMAND ns_unchanged ${CMAKE_SOURCE_DIR}/tests/reference/notes_0_9.txt)
endif()

option(NS_BUILD_SNAPSHOT "Build a tool that renders the editor to a PNG" OFF)
if(NS_BUILD_PLUGIN AND NS_BUILD_SNAPSHOT)
    add_executable(ns_editor_snapshot tools/EditorSnapshot.cpp)
    target_include_directories(ns_editor_snapshot PRIVATE $<TARGET_PROPERTY:NodalSelecta,INCLUDE_DIRECTORIES>)
    target_compile_definitions(ns_editor_snapshot PRIVATE $<TARGET_PROPERTY:NodalSelecta,COMPILE_DEFINITIONS>)
    target_link_libraries(ns_editor_snapshot PRIVATE NodalSelecta)
endif()
