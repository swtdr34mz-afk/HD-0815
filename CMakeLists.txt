# HD-0815 - the plugin (VST3; AU on the Mac, LV2 on Linux) and the standalone app, with JUCE 8.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
# JUCE comes from GitHub (or -DHD0815_JUCE_DIR=/path/to/JUCE).
cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()
# Windows: build the MSVC runtime into the plugin (no MSVCP140.dll needed). Must be set before project(),
# and MSVC is not known yet there, so check WIN32. Otherwise hosts with an older runtime DLL fail to scan it.
if(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# the version: the one in VERSION (the release's, the downloads', the one the DAW shows)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" HD0815_VERSION)
string(STRIP "${HD0815_VERSION}" HD0815_VERSION)
project(HD-0815 VERSION ${HD0815_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(HD0815_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(HD0815_JUCE_DIR)
    add_subdirectory(${HD0815_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

# HD0815_LOCAL_TEST: the VST3 alone, without ALSA, JACK or the X extensions (a build machine without them)
set(HD0815_FORMATS VST3 Standalone)
if(HD0815_LOCAL_TEST)
    set(HD0815_FORMATS VST3)
endif()
if(APPLE)
    list(APPEND HD0815_FORMATS AU)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT HD0815_LOCAL_TEST)
    list(APPEND HD0815_FORMATS LV2)
endif()

juce_add_plugin(Hd0815
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png"    # the app icon (tools/icon/make_icon.py in swtd-common)
    PRODUCT_NAME "HD-0815"
    COMPANY_NAME "swtdr34mz"
    BUNDLE_ID "com.swtdr34mz.hd0815"
    LV2URI "https://github.com/swtdr34mz-afk/HD-0815"
    PLUGIN_MANUFACTURER_CODE Swtd
    PLUGIN_CODE Hd85
    FORMATS ${HD0815_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    # the standalone's Audio/MIDI settings have a "Bluetooth MIDI" button; without this text macOS kills the app
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT "HD-0815 uses Bluetooth to connect Bluetooth MIDI keyboards and controllers.")

juce_add_binary_data(Hd0815Data SOURCES
    fonts/FiraSans-SemiBold.ttf
    fonts/FiraSans-Bold.ttf
    common/toggle/toggle-dark.png)

set(HD0815_SOURCES
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/ui/Panel.cpp
    src/ui/Render.cpp
    src/ui/ArtRender.cpp
    dsp/Engine.cpp
    dsp/Fx.cpp
    dsp/Voices.cpp
    dsp/Params.cpp
    dsp/Presets.cpp)
target_sources(Hd0815 PRIVATE ${HD0815_SOURCES})
target_include_directories(Hd0815 PRIVATE dsp src swtd-drag)

target_compile_definitions(Hd0815 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
if(HD0815_LOCAL_TEST)
    target_compile_definitions(Hd0815 PUBLIC JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0
        JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=0)
endif()

target_link_libraries(Hd0815 PRIVATE
    Hd0815Data
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# a picture of the editor, without a window (tools/snapshot.cpp): -DHD0815_SNAPSHOT=ON
option(HD0815_SNAPSHOT "build Hd0815Shot, the editor's picture" OFF)
if(HD0815_SNAPSHOT)
    juce_add_console_app(Hd0815Shot PRODUCT_NAME "Hd0815Shot")
    target_sources(Hd0815Shot PRIVATE tools/snapshot.cpp ${HD0815_SOURCES})
    target_include_directories(Hd0815Shot PRIVATE dsp src swtd-drag)
    target_compile_definitions(Hd0815Shot PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Build_Standalone=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
    target_link_libraries(Hd0815Shot PRIVATE Hd0815Data juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()


# the teaser, filmed by the plugin itself (tools/film.cpp; tools/edit_teaser.py cuts it): -DHD0815_FILM=ON
option(HD0815_FILM "build Hd0815Film, the teaser's frames and sound" OFF)
if(HD0815_FILM)
    juce_add_console_app(Hd0815Film PRODUCT_NAME "Hd0815Film")
    target_sources(Hd0815Film PRIVATE tools/film.cpp ${HD0815_SOURCES})
    target_include_directories(Hd0815Film PRIVATE dsp src swtd-drag)
    target_compile_definitions(Hd0815Film PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Build_Standalone=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
    target_link_libraries(Hd0815Film PRIVATE Hd0815Data juce::juce_audio_utils juce::juce_audio_formats juce::juce_recommended_config_flags)
endif()

# the plugin standard's own test: cmake -DSWTD_STANDARD=ON, target StandardTest (run by the build's job "standard")
include(common/tools/standard.cmake)
