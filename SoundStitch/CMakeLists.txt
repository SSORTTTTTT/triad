cmake_minimum_required(VERSION 3.22)
# Every new build for Thomas is the next generation: Sound Stitch V2, V3, ... Each is its own plug-in (own name and codes),
# so a DAW always shows the new one next to the old ones and never mixes them up. Raise SS_GEN for the next version.
set(SS_GEN 19)
# A repair or a small step of the same V: it takes the place of the one that is there (V17.0.1). Back to 0 when SS_GEN goes up.
set(SS_FIX 0)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")   # Windows: nothing else to install (no Visual C++ Redistributable)
project(SoundStitch VERSION ${SS_GEN}.0.${SS_FIX} LANGUAGES C CXX)
# Sound Stitch v1: the hit from one sound and the body from another, stitched in the middle.
# Built like Triad (JUCE 8.0.12, AU + VST3, Apple Silicon .pkg from Build-Mac.command).
set(SS_PRODUCT_NAME "Sound Stitch V${SS_GEN}")
if(SS_GEN LESS 10)
    set(SS_PLUGIN_CODE "SSt${SS_GEN}")
else()
    set(SS_PLUGIN_CODE "Ss${SS_GEN}")   # V10-V99: still four characters (Apple wants exactly four)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8 /bigobj /MP)
endif()
# Where the plug-in looks for a newer one (V16). Built into every copy, so it never changes; empty: no updates at all.
set(SS_UPDATE_ADDRESS "https://github.com/SSORTTTTTT/triad-downloads/releases/download/sound-stitch/latest.json" CACHE STRING "The address of latest.json")
option(SS_BUILD_TESTS "Build the engine and interface tests" ON)
option(SS_BUILD_PLUGIN "Build the plug-in" ON)
option(SS_ENGINE_ONLY "Tests: the engine only (no interface)" OFF)
set(JUCE_SOURCE_DIR "" CACHE PATH "Existing JUCE 8.0.12 checkout (optional)")
if(JUCE_SOURCE_DIR)
    add_subdirectory("${JUCE_SOURCE_DIR}" JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 29396c22c93392d6738e021b83196283d6e4d850 GIT_SHALLOW FALSE)
    FetchContent_MakeAvailable(JUCE)
endif()
if(WIN32)   # Windows fits small letters to the pixel grid ("Drive" looked like "Dnve"): JUCE's text gets the letters' own shapes and places, as on the Mac
    set(ss_d2d "${juce_SOURCE_DIR}/modules/juce_graphics/native/juce_Direct2DGraphicsContext_windows.cpp")
    if(JUCE_SOURCE_DIR)
        set(ss_d2d "${JUCE_SOURCE_DIR}/modules/juce_graphics/native/juce_Direct2DGraphicsContext_windows.cpp")
    endif()
    file(READ "${ss_d2d}" ss_text)
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/Windows/PlainText.inc" ss_plain)
    if(NOT ss_text MATCHES "Sound Stitch:")
        string(REPLACE "    if (! tryDrawColourGlyphs())\n" "${ss_plain}    if (! tryDrawColourGlyphs())\n" ss_text "${ss_text}")
        if(NOT ss_text MATCHES "Sound Stitch:")
            message(FATAL_ERROR "JUCE's text drawing has changed: Windows/PlainText.inc finds no place")
        endif()
        file(WRITE "${ss_d2d}" "${ss_text}")
    endif()
endif()

juce_add_binary_data(SoundStitchFonts SOURCES
    Resources/Fonts/FiraSans-Regular.ttf Resources/Fonts/FiraSans-Medium.ttf Resources/Fonts/FiraSans-Bold.ttf
    Resources/Fonts/AnonymousPro-Regular.ttf Resources/Fonts/AnonymousPro-Bold.ttf
    Resources/Fonts/Poppins-Light.ttf Resources/Fonts/Poppins-Regular.ttf Resources/Fonts/Poppins-Medium.ttf Resources/Fonts/Poppins-Bold.ttf
    Resources/Fonts/Inter-Light.otf Resources/Fonts/Inter-Regular.otf Resources/Fonts/Inter-Medium.otf Resources/Fonts/Inter-SemiBold.otf)
set_target_properties(SoundStitchFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(SS_ENGINE_SOURCES Source/Effects.cpp Source/Shapes.cpp Source/Impulse.cpp Source/Verb.cpp Source/Filters.cpp Source/Engine.cpp Source/Presets.cpp Source/SoundSet.cpp Source/Mutation.cpp)
set(SS_UI_SOURCES Source/Triad/Look.cpp Source/Triad/Theme.cpp Source/Triad/Settings.cpp
    Source/Ui.cpp Source/NightIcons.cpp Source/Signs.cpp Source/FxArt.cpp Source/FxEditor.cpp Source/HandPaint.cpp Source/FxLive.cpp Source/FxSpaces.cpp Source/FxViews.cpp Source/Panels.cpp Source/SpaceBox.cpp Source/FxShelf.cpp Source/OpeningLight.cpp Source/PresetBox.cpp Source/MutateLights.cpp Source/MutateMenu.cpp Source/Modes.cpp Source/Hints.cpp Source/Settings.cpp Source/NewVersion.cpp Source/Caps.cpp Source/PluginEditor.cpp Source/PluginProcessor.cpp Source/MacKeysOther.cpp)
if(APPLE)
    list(APPEND SS_UI_SOURCES Source/MacKeys.mm)
    set_source_files_properties(Source/MacKeys.mm PROPERTIES LANGUAGE CXX COMPILE_OPTIONS "-xobjective-c++")
endif()
if(NOT MSVC)   # the pictures' square roots: several points at once
    set_source_files_properties(Source/FxLive.cpp Source/FxSpaces.cpp Source/OpeningLight.cpp PROPERTIES COMPILE_OPTIONS "-fno-math-errno")
endif()
set(SS_DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=0 JUCE_USE_XRENDER=0
    SS_PRODUCT_NAME="${SS_PRODUCT_NAME}" SS_VERSION="${PROJECT_VERSION}" SS_GEN=${SS_GEN} SS_UPDATE_ADDRESS="${SS_UPDATE_ADDRESS}")

if(SS_BUILD_PLUGIN)
    set(SS_FORMATS VST3)
    if(APPLE)
        list(APPEND SS_FORMATS AU)
    endif()
    juce_add_plugin(SoundStitch
        COMPANY_NAME "Thomas Ross" BUNDLE_ID "audio.thomasross.soundstitch.v${SS_GEN}"
        PLUGIN_MANUFACTURER_CODE Tsrt PLUGIN_CODE ${SS_PLUGIN_CODE}
        PRODUCT_NAME "${SS_PRODUCT_NAME}" FORMATS ${SS_FORMATS}
        IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE COPY_PLUGIN_AFTER_BUILD FALSE
        VST3_CATEGORIES Instrument Sampler AU_MAIN_TYPE kAudioUnitType_MusicDevice)
    target_sources(SoundStitch PRIVATE ${SS_ENGINE_SOURCES} ${SS_UI_SOURCES})
    target_include_directories(SoundStitch PRIVATE Source Source/Triad)
    target_compile_definitions(SoundStitch PUBLIC ${SS_DEFS})
    target_link_libraries(SoundStitch PRIVATE SoundStitchFonts juce::juce_audio_processors juce::juce_audio_formats
        juce::juce_dsp juce::juce_gui_extra juce::juce_cryptography PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()

if(SS_BUILD_TESTS)
    juce_add_console_app(SoundStitchTests PRODUCT_NAME "Sound Stitch Tests")
    if(SS_ENGINE_ONLY)
        target_sources(SoundStitchTests PRIVATE Tests/V11Engine.cpp Tests/V12Engine.cpp Source/PluginProcessor.cpp ${SS_ENGINE_SOURCES})
        target_compile_definitions(SoundStitchTests PUBLIC SS_ENGINE_ONLY=1)
    else()
        target_sources(SoundStitchTests PRIVATE Tests/Tests.cpp Tests/V11Engine.cpp Tests/V12Engine.cpp Tests/V11Ui.cpp Tests/V12Ui.cpp Tests/fxideas/a1.cpp Tests/fxideas/a2.cpp Tests/fxideas/a3.cpp Tests/fxideas/a4.cpp Tests/fxideas/b1.cpp Tests/fxideas/b2.cpp Tests/fxideas/b3.cpp Tests/fxideas/c1.cpp Tests/fxideas/d1.cpp Tests/fxideas/page.cpp Tests/fxideas/rain.cpp Tests/fxideas/verb12.cpp Tests/fxideas/v12common.cpp Tests/fxideas/v12anim.cpp Tests/fxideas/v12verb.cpp Tests/fxideas/v12page.cpp Tests/fxideas/v12dist.cpp Tests/fxideas/v12light.cpp Tests/fxideas/v12react.cpp Tests/fxideas/v12multi.cpp Tests/fxideas/v12rooms.cpp Tests/fxideas/v12fire.cpp Tests/fxideas/v12modes.cpp Tests/fxideas/v12modes2.cpp Tests/fxideas/v12modes3.cpp Tests/fxideas/v12modes4.cpp Tests/fxideas/v12modes5.cpp Tests/fxideas/v12modes6.cpp Tests/fxideas/v12adv.cpp Tests/fxideas/v12adv2.cpp Tests/fxideas/v12knobs.cpp Tests/fxideas/v12caps.cpp Tests/fxideas/v12moves.cpp Tests/fxideas/v12water.cpp Tests/fxideas/v12ambient.cpp Tests/fxideas/v13rooms.cpp Tests/fxideas/v13rooms2.cpp Tests/fxideas/v13rooms3.cpp Tests/fxideas/v13rooms4.cpp Tests/fxideas/v13satur.cpp Tests/fxideas/v14hits.cpp Tests/fxideas/v14arrows.cpp Tests/fxideas/v14pages.cpp Tests/fxideas/v14icons.cpp Tests/fxideas/v14metal.cpp Tests/fxideas/v14words.cpp Tests/fxideas/v15films.cpp Tests/fxideas/v15a.cpp Tests/fxideas/v15b.cpp Tests/fxideas/v15c.cpp Tests/fxideas/v15d.cpp Tests/fxideas/v15e.cpp Tests/fxideas/v15f.cpp Tests/fxideas/v15g.cpp Tests/fxideas/v15h.cpp Tests/fxideas/v15i.cpp Tests/fxideas/v15j.cpp Tests/fxideas/v15k.cpp Tests/fxideas/v15l.cpp Tests/fxideas/v15loud.cpp Tests/fxideas/v16a.cpp Tests/fxideas/v16b.cpp Tests/Sounds13.cpp Tests/V13Engine.cpp Tests/V13Ui.cpp Tests/V13More.cpp Tests/V13Tour.cpp Tests/V15Ui.cpp Tests/V16.cpp Tests/V17.cpp Tests/fxideas/main.cpp ${SS_ENGINE_SOURCES} ${SS_UI_SOURCES})
    endif()
    target_include_directories(SoundStitchTests PRIVATE Source Source/Triad)
    target_compile_definitions(SoundStitchTests PUBLIC ${SS_DEFS} SS_TESTS=1 JUCE_MODAL_LOOPS_PERMITTED=1 JucePlugin_Name="Sound Stitch"
        JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1 JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0)
    if(MSVC)   # the films' pipe to ffmpeg
        target_compile_definitions(SoundStitchTests PRIVATE popen=_popen pclose=_pclose _CRT_SECURE_NO_WARNINGS=1)
    endif()
    target_link_libraries(SoundStitchTests PRIVATE SoundStitchFonts juce::juce_audio_processors juce::juce_audio_formats
        juce::juce_dsp juce::juce_gui_extra juce::juce_cryptography PUBLIC juce::juce_recommended_config_flags)
endif()
