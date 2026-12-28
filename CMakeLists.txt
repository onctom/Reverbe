cmake_minimum_required(VERSION 3.22)

project(Reverbe
    VERSION 1.0.0
    DESCRIPTION "Vintage-inspired stereo reverb pedal with Spring, Hall and Plate modes"
    LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")
endif()

#===============================================================================
# Options
#===============================================================================
option(REVERBE_BUILD_TOOLS "Build the off-screen GUI preview tool" OFF)
option(REVERBE_BUILD_TESTS "Build the DSP and processor smoke tests" OFF)
option(REVERBE_ENABLE_LV2 "Also build an LV2 plug-in on Linux" OFF)

#===============================================================================
# JUCE: prefer a local checkout, otherwise fetch the pinned release
#===============================================================================
set(JUCE_DIR "$ENV{JUCE_DIR}" CACHE PATH
    "Path to a JUCE source tree. If empty, local ~/JUCE or FetchContent is used.")

if (NOT JUCE_DIR)
    if (EXISTS "$ENV{HOME}/JUCE/CMakeLists.txt")
        set(JUCE_DIR "$ENV{HOME}/JUCE" CACHE PATH
            "Path to a JUCE source tree. If empty, local ~/JUCE or FetchContent is used." FORCE)
    elseif (EXISTS "$ENV{USERPROFILE}/JUCE/CMakeLists.txt")
        set(JUCE_DIR "$ENV{USERPROFILE}/JUCE" CACHE PATH
            "Path to a JUCE source tree. If empty, local ~/JUCE or FetchContent is used." FORCE)
    endif()
endif()

if (JUCE_DIR)
    message(STATUS "Reverbe: using local JUCE from ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    message(STATUS "Reverbe: fetching JUCE 9.0.7 from GitHub")
    include(FetchContent)

    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.7
        GIT_SHALLOW    TRUE)

    FetchContent_MakeAvailable(JUCE)
endif()

#===============================================================================
# Plug-in formats
#===============================================================================
set(REVERBE_PLUGIN_FORMATS VST3 Standalone)

if (APPLE)
    list(APPEND REVERBE_PLUGIN_FORMATS AU)
endif()

if (UNIX AND NOT APPLE AND REVERBE_ENABLE_LV2)
    list(APPEND REVERBE_PLUGIN_FORMATS LV2)
endif()

#===============================================================================
# Sources
#===============================================================================
set(REVERBE_SOURCES
    Source/Parameters.cpp
    Source/dsp/ReverbEngine.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/ui/Theme.cpp
    Source/ui/ReverbKnob.cpp
    Source/ui/ModeSwitch.cpp
    Source/ui/FootSwitch.cpp
    Source/ui/StatusLed.cpp
    Source/ui/MainPanel.cpp)

set(REVERBE_HEADERS
    Source/Parameters.h
    Source/Version.h
    Source/dsp/ReverbEngine.h
    Source/PluginProcessor.h
    Source/PluginEditor.h
    Source/ui/Theme.h
    Source/ui/ReverbKnob.h
    Source/ui/ModeSwitch.h
    Source/ui/FootSwitch.h
    Source/ui/StatusLed.h
    Source/ui/MainPanel.h)

#===============================================================================
# Embedded brand asset and typefaces
#===============================================================================
juce_add_binary_data(ReverbeAssets
    HEADER_NAME ReverbeAssets.h
    NAMESPACE   ReverbeAssets
    SOURCES
        Assets/onctom_logo.png
        Assets/fonts/BarlowCondensed-Medium.ttf
        Assets/fonts/BarlowCondensed-SemiBold.ttf
        Assets/fonts/Quicksand_Bold.ttf
        Assets/fonts/Quicksand_Medium.ttf)

#===============================================================================
# Plug-in target
#===============================================================================
juce_add_plugin(Reverbe
    COMPANY_NAME              "oncTom"
    BUNDLE_ID                 "com.onctom.reverbe"
    PRODUCT_NAME              "Reverbe"
    PLUGIN_NAME               "Reverbe"
    DESCRIPTION               "Vintage-inspired stereo reverb pedal with Spring, Hall and Plate modes"
    VERSION                   ${PROJECT_VERSION}
    BUILD_VERSION             ${PROJECT_VERSION}
    PLUGIN_MANUFACTURER_CODE  Onct
    PLUGIN_CODE               Rvrb
    IS_SYNTH                  FALSE
    IS_MIDI_EFFECT            FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    VST3_CATEGORIES           "Fx|Reverb"
    LV2URI                    "urn:onctom:reverbe"
    ICON_BIG                  "Assets/onctom_logo.png"
    ICON_SMALL                "Assets/onctom_logo.png"
    FORMATS                   ${REVERBE_PLUGIN_FORMATS}
    COPY_PLUGIN_AFTER_BUILD   FALSE)

target_sources(Reverbe PRIVATE ${REVERBE_SOURCES} ${REVERBE_HEADERS})
target_include_directories(Reverbe PRIVATE Source)

target_compile_definitions(Reverbe PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(Reverbe
    PRIVATE
        ReverbeAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

#===============================================================================
# Off-screen GUI preview renderer
#===============================================================================
if (REVERBE_BUILD_TOOLS)
    juce_add_console_app(ReverbePreview
        PRODUCT_NAME "ReverbePreview")

    target_sources(ReverbePreview PRIVATE
        Tools/PreviewRender.cpp
        ${REVERBE_SOURCES}
        ${REVERBE_HEADERS})

    target_include_directories(ReverbePreview PRIVATE Source)

    target_compile_definitions(ReverbePreview PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_MODAL_LOOPS_PERMITTED=1)

    target_link_libraries(ReverbePreview
        PRIVATE
            ReverbeAssets
            juce::juce_audio_utils
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()

#===============================================================================
# Smoke tests
#===============================================================================
if (REVERBE_BUILD_TESTS)
    juce_add_console_app(ReverbeTests
        PRODUCT_NAME "ReverbeTests")

    target_sources(ReverbeTests PRIVATE
        Tests/SmokeTests.cpp
        ${REVERBE_SOURCES}
        ${REVERBE_HEADERS})

    target_include_directories(ReverbeTests PRIVATE Source)

    target_compile_definitions(ReverbeTests PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0)

    target_link_libraries(ReverbeTests
        PRIVATE
            ReverbeAssets
            juce::juce_audio_utils
            juce::juce_gui_extra
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

    enable_testing()
    add_test(NAME ReverbSmoke COMMAND ReverbeTests)
endif()

#===============================================================================
# Helper target: configure once, then build every target from the IDE
#===============================================================================
if (TARGET ReverbePreview OR TARGET ReverbeTests)
    add_custom_target(ReverbeDeveloperTargets
        COMMENT "Developer tools and tests are enabled")
endif()
