cmake_minimum_required(VERSION 3.22)
# Windows: the C++ runtime is built into each plug-in, so it loads on PCs without the Visual C++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project(Triad VERSION 0.29.0 LANGUAGES C CXX)
# Installed as "Triad v29.vst3" / "Triad v29.component"; the plug-in IDs are unchanged from Triad 0.1,
# so projects made with the earlier "Triad", "Triad v2" ... "Triad v28" open with Triad v29.
# Each new release gets the next name (v9, v10, ...) and replaces the earlier ones when installed.
set(TRIAD_PRODUCT_NAME "Triad v29")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(TRIAD_BUILD_TESTS "Build integration tests and a test effect" ON)
option(TRIAD_BUILD_STANDALONE "Also build a standalone app (development only, not shipped)" OFF)
option(TRIAD_BUILD_MOCKUPS "Mock-up renderer: pictures of the window drawn by Triad's own code (development only)" OFF)
# Where the updater looks (0.27.0): latest.json beside the newest installers, on a page of its own, so that the code can be private. Empty: no updater at all.
set(TRIAD_UPDATE_ADDRESS "https://github.com/SSORTTTTTT/triad-downloads/releases/latest/download/latest.json" CACHE STRING "The updater's address")
option(TRIAD_SIZE_OPTIMISED "Optimise framework/UI code for size (audio path stays -O3) and use LTO" ON)
set(JUCE_SOURCE_DIR "" CACHE PATH "Existing JUCE 8.0.12 checkout (optional)")
if(JUCE_SOURCE_DIR)
    add_subdirectory("${JUCE_SOURCE_DIR}" JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 29396c22c93392d6738e021b83196283d6e4d850 GIT_SHALLOW FALSE)
    FetchContent_MakeAvailable(JUCE)
endif()
set(TRIAD_FORMATS VST3)
if(APPLE)
    list(APPEND TRIAD_FORMATS AU)
endif()
if(TRIAD_BUILD_STANDALONE)
    list(APPEND TRIAD_FORMATS Standalone)
endif()
juce_add_plugin(Triad
    COMPANY_NAME "Thomas Ross" BUNDLE_ID "audio.thomasross.triad"
    PLUGIN_MANUFACTURER_CODE Tsrt PLUGIN_CODE Trid
    PRODUCT_NAME "${TRIAD_PRODUCT_NAME}" FORMATS ${TRIAD_FORMATS}
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE VST3_CATEGORIES Fx Tools
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Triad uses audio input to process your sound.")
target_sources(Triad PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp Source/CrossoverDisplay.cpp
    Source/BandStrip.cpp Source/PluginCatalog.cpp Source/AudioUnitList.cpp Source/Modulation.cpp Source/Settings.cpp
    Source/Widgets.cpp Source/Look.cpp Source/MovingIcons.cpp Source/InkMenu.cpp Source/SettingsPanel.cpp Source/Updater.cpp Source/TriadSigns.cpp Source/ShapePanel.cpp Source/LfoPage.cpp Source/LfoMenu.cpp Source/MoveMenu.cpp Source/LearnFilm.cpp Source/MatrixPage.cpp Source/PlatformWindows.cpp
    Source/Generator.cpp Source/ShapeLibrary.cpp Source/TriadTime.cpp Source/Theme.cpp Source/LookColours.cpp Source/PluginSearch.cpp Source/FactoryPresets.cpp)
if(APPLE)
    target_sources(Triad PRIVATE Source/PlatformWindowsMac.mm)
endif()
target_compile_definitions(Triad PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1
    JUCE_PLUGINHOST_AU=$<IF:$<PLATFORM_ID:Darwin>,1,0> JUCE_PLUGINHOST_VST=0
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0
    TRIAD_PRODUCT_NAME="${TRIAD_PRODUCT_NAME}" TRIAD_VERSION="${PROJECT_VERSION}" TRIAD_UPDATE_ADDRESS="${TRIAD_UPDATE_ADDRESS}")
# Only the JUCE modules the plugin uses: plugin hosting + UI. No juce_audio_utils / juce_dsp
# (they add audio-device I/O and the FLAC/Ogg/WAV/AIFF codecs, none of which Triad needs).
target_link_libraries(Triad PRIVATE juce::juce_audio_processors juce::juce_cryptography PUBLIC juce::juce_recommended_warning_flags)
# Sound Stitch's look (Source/Stitch/StitchBridge.h): its own knobs, faders, menus, colours and type, compiled from
# SoundStitch/Source as they are, not copied. Its copy of Triad's Look / Theme / Settings is Triad's own files here.
set(TRIAD_SS "${CMAKE_CURRENT_SOURCE_DIR}/SoundStitch")
set(TRIAD_STITCH_SOURCES "${TRIAD_SS}/Source/Ui.cpp" "${TRIAD_SS}/Source/Caps.cpp" "${TRIAD_SS}/Source/NightIcons.cpp"
    "${TRIAD_SS}/Source/Signs.cpp" "${TRIAD_SS}/Source/Hints.cpp"   # (0.25.0) undo and redo, Prev and Next; the hints and typing in values
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Stitch/LiveFx.cpp" "${TRIAD_SS}/Source/Impulse.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/Source/Stitch/LiveVerb.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/Source/Stitch/LiveFilter.cpp" "${TRIAD_SS}/Source/Engine.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Stitch/StitchBridge.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/Source/Stitch/ChoiceSigns.cpp")
set_source_files_properties(${TRIAD_STITCH_SOURCES} PROPERTIES INCLUDE_DIRECTORIES "${TRIAD_SS}/Source;${TRIAD_SS}/Source/Triad")
juce_add_binary_data(TriadStitchFonts SOURCES
    "${TRIAD_SS}/Resources/Fonts/Inter-Light.otf" "${TRIAD_SS}/Resources/Fonts/Inter-Regular.otf"
    "${TRIAD_SS}/Resources/Fonts/Inter-Medium.otf" "${TRIAD_SS}/Resources/Fonts/Inter-SemiBold.otf"
    "${TRIAD_SS}/Resources/Fonts/FiraSans-Regular.ttf" "${TRIAD_SS}/Resources/Fonts/FiraSans-Medium.ttf" "${TRIAD_SS}/Resources/Fonts/FiraSans-Bold.ttf"
    "${TRIAD_SS}/Resources/Fonts/AnonymousPro-Regular.ttf" "${TRIAD_SS}/Resources/Fonts/AnonymousPro-Bold.ttf"
    "${TRIAD_SS}/Resources/Fonts/Poppins-Light.ttf" "${TRIAD_SS}/Resources/Fonts/Poppins-Regular.ttf"
    "${TRIAD_SS}/Resources/Fonts/Poppins-Medium.ttf" "${TRIAD_SS}/Resources/Fonts/Poppins-Bold.ttf")
set_target_properties(TriadStitchFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)
function(triad_add_stitch target)
    target_sources(${target} PRIVATE ${TRIAD_STITCH_SOURCES} "${CMAKE_CURRENT_SOURCE_DIR}/Source/Stitch/StitchWidgets.cpp")
    target_link_libraries(${target} PRIVATE TriadStitchFonts juce::juce_gui_extra juce::juce_audio_formats juce::juce_dsp)
endfunction()
triad_add_stitch(Triad)
# The presets Triad comes with (0.27.0): the files in Presets/ as one zip inside the plug-in (Source/FactoryPresets.cpp reads it). Presets/index.txt says which there are.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Presets/index.txt")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/presets")
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${CMAKE_CURRENT_BINARY_DIR}/presets/TriadPresets.zip" --format=zip index.txt Mix Motion Time
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/Presets" COMMAND_ERROR_IS_FATAL ANY)
juce_add_binary_data(TriadPresetPack HEADER_NAME TriadPresetPack.h NAMESPACE TriadPresetPack SOURCES "${CMAKE_CURRENT_BINARY_DIR}/presets/TriadPresets.zip")
set_target_properties(TriadPresetPack PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(Triad PRIVATE TriadPresetPack)
# Sound Stitch's effects, built in (0.24.0): LiveFx plays them, StitchFace has their knobs and pictures (Sound Stitch's own
# files, unchanged), StitchFx is the plug-in Triad loads.
# The light under the Filter's line at half its strength in Triad (0.27.0; Thomas: a loud sound made it so white that the filter could not be seen).
# Sound Stitch's own file stays as it is: Triad compiles a copy of it with that one number changed.
set(TRIAD_FX_LIVE "${CMAKE_CURRENT_BINARY_DIR}/triad_fx/FxLive.cpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${TRIAD_SS}/Source/FxLive.cpp")
file(READ "${TRIAD_SS}/Source/FxLive.cpp" TRIAD_FX_TEXT)
string(REPLACE "w = .07 + (.16 + 1.5 * h) * q *" "w = .05 + .5 * (.16 + 1.5 * h) * q *" TRIAD_FX_HALF "${TRIAD_FX_TEXT}")
if("${TRIAD_FX_HALF}" STREQUAL "${TRIAD_FX_TEXT}")
    message(FATAL_ERROR "The Filter's light is no longer where it was in FxLive.cpp (tinted)")
endif()
# And without the little waveform in the corner of its picture (0.28.0; Thomas: "I just don't like that little waveform being in the background anymore").
# When Sound Stitch's own file has none any more, there is nothing left to take out here.
string(REPLACE "beat.past->size() > 10) { const d w = 112" "beat.past->size() > 1000000) { const d w = 112" TRIAD_FX_HALF "${TRIAD_FX_HALF}")
file(CONFIGURE OUTPUT "${TRIAD_FX_LIVE}" CONTENT "@TRIAD_FX_HALF@" @ONLY)
# And a third copy, only for the Distortion's sixteen small pictures (0.29.0; Thomas: "really bad quality": they moved five times a second). All sixteen cost 80 ms on the window's thread. This copy has a
# namespace of its own, keeps what it is drawing apart for every thread (thread_local), and has as many points as a small picture can show: TypePanel.h draws with it beside the window's thread.
function(triad_swap text from to)   # each has to be there, so nothing gets lost silently when Sound Stitch's files change
    string(FIND "${${text}}" "${from}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "The small pictures: not found in Sound Stitch's drawing code any more: ${from}")
    endif()
    string(REPLACE "${from}" "${to}" swapped "${${text}}")
    set(${text} "${swapped}" PARENT_SCOPE)
endfunction()
set(TRIAD_FX_SMALL "${CMAKE_CURRENT_BINARY_DIR}/triad_fx/FxLiveSmall.cpp")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${TRIAD_SS}/Source/FxKit.h")
file(READ "${TRIAD_SS}/Source/FxKit.h" TRIAD_KIT)
triad_swap(TRIAD_KIT "namespace ss::ui::live" "namespace ss::ui::livesmall")
triad_swap(TRIAD_KIT "inline juce::Graphics* G = nullptr" "inline int fewer (int n) { return n > 100 ? juce::jmax (100, n * 2 / 5) : n; }\ninline thread_local juce::Graphics* G = nullptr")
triad_swap(TRIAD_KIT "inline d p = 0, a = 0, J = 0" "inline thread_local d p = 0, a = 0, J = 0")
triad_swap(TRIAD_KIT "inline juce::Colour col" "inline thread_local juce::Colour col")
triad_swap(TRIAD_KIT "inline d shine = 1, pale = 0" "inline thread_local d shine = 1, pale = 0")
triad_swap(TRIAD_KIT "juce::SystemStats::getNumCpus() >= 6 ? 4 : 2" "1")
triad_swap(TRIAD_KIT "{ if (al <= 0.01) return; juce::Path q; for (int i = 0; i <= n; ++i) { const P z = f ((d) i / n)" "{ if (al <= 0.01) return; n = fewer (n); juce::Path q; for (int i = 0; i <= n; ++i) { const P z = f ((d) i / n)")
set(TRIAD_FX_TINY "${TRIAD_FX_HALF}")
triad_swap(TRIAD_FX_TINY "namespace ss::ui::live" "namespace ss::ui::livesmall")
triad_swap(TRIAD_FX_TINY "using namespace live;" "using namespace livesmall; namespace spaces = ss::ui::live::spaces;")
triad_swap(TRIAD_FX_TINY " live::" " livesmall::")
triad_swap(TRIAD_FX_TINY "juce::Image im (juce::Image::ARGB, nx, ny, true)" "juce::Image im (juce::Image::ARGB, nx, ny, true, juce::SoftwareImageType())")
triad_swap(TRIAD_KIT "#pragma once" "")
triad_swap(TRIAD_FX_TINY "namespace ss::ui::fxart\n{" "namespace ss::ui::fxartsmall\n{\nusing fxart::Live; bool isLive (const Effect&); std::vector<double> liveValues (const Effect&); double liveSpeed (const Effect&); double liveEvery (const Effect&); bool liveGlides (const juce::String&, size_t); int distortionWay (int); bool movedByHits (const Effect&); double power (const juce::String&, const std::vector<double>&); double hitForce (const std::vector<double>&); void drawLive (juce::Graphics&, juce::Rectangle<float>, const juce::String&, juce::Colour, const Live&);")
triad_swap(TRIAD_FX_TINY "double LoudLight::step" "struct LoudLight { double lit = 0, floor = 0; double step (double, double, bool); };\ndouble LoudLight::step")
triad_swap(TRIAD_FX_TINY "struct Beat {" "thread_local struct Beat {")
triad_swap(TRIAD_FX_TINY "d wideX = 1;" "thread_local d wideX = 1;")
triad_swap(TRIAD_FX_TINY "d D = 0, T = 0;" "thread_local d D = 0, T = 0;")
triad_swap(TRIAD_FX_TINY "struct Hit {" "thread_local struct Hit {")
triad_swap(TRIAD_FX_TINY "static LavaBlob b[11]" "static thread_local LavaBlob b[11]")
triad_swap(TRIAD_FX_TINY "int n = 260) { juce::Path q;" "int n = 260) { n = fewer (n); juce::Path q;")
triad_swap(TRIAD_FX_TINY "template <class Fn> void field (Fn f, int nx = 205)\n{" "template <class Fn> void field (Fn f, int nx = 205)\n{\n    nx = nx / 2;")
triad_swap(TRIAD_FX_TINY "#include \"FxKit.h\"" "${TRIAD_KIT}")
file(CONFIGURE OUTPUT "${TRIAD_FX_SMALL}" CONTENT "@TRIAD_FX_TINY@" @ONLY)
set(TRIAD_FX_FACES "${TRIAD_SS}/Source/FxArt.cpp" "${TRIAD_FX_LIVE}" "${TRIAD_FX_SMALL}" "${TRIAD_SS}/Source/FxEditor.cpp" "${TRIAD_SS}/Source/FxViews.cpp"
    "${TRIAD_SS}/Source/FxSpaces.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/Source/Stitch/StitchFace.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/Stitch/StitchPresets.cpp")   # the preset menu (0.27.0: Triad's own, with sections)
set_source_files_properties(${TRIAD_FX_FACES} PROPERTIES INCLUDE_DIRECTORIES "${TRIAD_SS}/Source;${TRIAD_SS}/Source/Triad")
if(NOT MSVC)   # (as SoundStitch/CMakeLists.txt) the pictures' square roots: several points at once; at full speed also in the small build
    set_source_files_properties("${TRIAD_FX_LIVE}" "${TRIAD_FX_SMALL}" "${TRIAD_SS}/Source/FxSpaces.cpp" PROPERTIES COMPILE_OPTIONS "-fno-math-errno;$<$<CONFIG:Release>:-O3>")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")   # Clang on Windows: the same, in its spelling there; and names in templates looked up where they stand, as everywhere else
    set_source_files_properties("${TRIAD_FX_LIVE}" "${TRIAD_FX_SMALL}" "${TRIAD_SS}/Source/FxSpaces.cpp" PROPERTIES COMPILE_OPTIONS "/Zc:twoPhase;/clang:-fno-math-errno;$<$<CONFIG:Release>:/clang:-O3>")
endif()
target_sources(Triad PRIVATE ${TRIAD_FX_FACES} Source/Stitch/StitchFx.cpp)
if(TRIAD_BUILD_STANDALONE)
    target_link_libraries(Triad PRIVATE juce::juce_audio_utils)
endif()
if(APPLE)
    # AudioToolbox lists Audio Units (effects vs instruments) without loading them;
    # CoreAudioKit provides the generic editor view used when hosting Audio Units.
    target_link_libraries(Triad PUBLIC "-framework AudioToolbox" "-framework CoreAudioKit")
endif()
# "Triad Time": Triad's time and volume gate (built into Triad) as a plug-in of its own, for any track in any DAW.
set(TRIAD_TIME_FORMATS VST3)
if(APPLE)
    list(APPEND TRIAD_TIME_FORMATS AU)
endif()
juce_add_plugin(TriadTime
    COMPANY_NAME "Thomas Ross" BUNDLE_ID "audio.thomasross.triadtime"
    PLUGIN_MANUFACTURER_CODE Tsrt PLUGIN_CODE TrTm
    PRODUCT_NAME "Triad Time" FORMATS ${TRIAD_TIME_FORMATS}
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE VST3_CATEGORIES Fx)
target_sources(TriadTime PRIVATE Source/TriadTime.cpp Source/SettingsPanel.cpp Source/Updater.cpp Source/TriadSigns.cpp Source/ShapePanel.cpp Source/Look.cpp Source/MovingIcons.cpp Source/InkMenu.cpp Source/Modulation.cpp
    Source/Generator.cpp Source/ShapeLibrary.cpp Source/Settings.cpp Source/Theme.cpp Source/LookColours.cpp)
triad_add_stitch(TriadTime)   # Sound Stitch's look (Triad Time's window has it)
target_compile_definitions(TriadTime PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=0 JUCE_PLUGINHOST_AU=0 JUCE_PLUGINHOST_VST=0
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 TRIAD_TIME_PLUGIN=1
    TRIAD_VERSION="${PROJECT_VERSION}" TRIAD_UPDATE_ADDRESS="${TRIAD_UPDATE_ADDRESS}")
target_link_libraries(TriadTime PRIVATE juce::juce_audio_processors juce::juce_cryptography PUBLIC juce::juce_recommended_warning_flags)
# "Triad Split": Triad's band split as a plug-in of its own (split mode): one band per track or mixer insert,
# with linked dividers, and every band on its own output.
juce_add_plugin(TriadSplit
    COMPANY_NAME "Thomas Ross" BUNDLE_ID "audio.thomasross.triadsplit"
    PLUGIN_MANUFACTURER_CODE Tsrt PLUGIN_CODE TrSp
    PRODUCT_NAME "Triad Split" FORMATS ${TRIAD_TIME_FORMATS}
    IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE VST3_CATEGORIES Fx Tools)
target_sources(TriadSplit PRIVATE Source/SettingsPanel.cpp Source/Updater.cpp Source/ShapePanel.cpp Source/MovingIcons.cpp Source/InkMenu.cpp Source/Modulation.cpp Source/Generator.cpp Source/ShapeLibrary.cpp   # (its settings, as Triad's)
    Source/TriadSplit.cpp Source/SplitLink.cpp Source/CrossoverDisplay.cpp Source/Look.cpp Source/TriadSigns.cpp
    Source/Settings.cpp Source/Theme.cpp Source/LookColours.cpp)
triad_add_stitch(TriadSplit)   # Sound Stitch's look (0.26.0: Triad Split's window has it too)
if(APPLE)
    target_sources(TriadSplit PRIVATE Source/SplitLinkMac.mm)
endif()
target_compile_definitions(TriadSplit PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=0 JUCE_PLUGINHOST_AU=0 JUCE_PLUGINHOST_VST=0
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 TRIAD_SPLIT_PLUGIN=1
    TRIAD_VERSION="${PROJECT_VERSION}" TRIAD_UPDATE_ADDRESS="${TRIAD_UPDATE_ADDRESS}")
target_link_libraries(TriadSplit PRIVATE juce::juce_audio_processors juce::juce_cryptography PUBLIC juce::juce_recommended_warning_flags)
# "Triad Scanner": a small helper that opens a plug-in in its own process when Triad cannot tell
# from disk whether it is an effect, so a plug-in that crashes while being checked cannot take
# the DAW down. It is copied into every plug-in bundle as Contents/Helpers/Triad Scanner.
juce_add_console_app(TriadScanner PRODUCT_NAME "Triad Scanner")
target_sources(TriadScanner PRIVATE Source/Scanner.cpp)
target_compile_definitions(TriadScanner PRIVATE
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=0 JUCE_PLUGINHOST_VST=0
    JUCE_PLUGINHOST_LADSPA=0 JUCE_PLUGINHOST_LV2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(TriadScanner PRIVATE juce::juce_audio_processors_headless PUBLIC juce::juce_recommended_warning_flags)
if(WIN32)   # JUCE names console apps after the target on Windows; Triad looks for "Helpers/Triad Scanner.exe"
    set_target_properties(TriadScanner PROPERTIES OUTPUT_NAME "Triad Scanner")
endif()
foreach(target IN ITEMS Triad TriadTime TriadSplit TriadScanner)
    if(TRIAD_SIZE_OPTIMISED AND NOT MSVC)
        # Framework and UI code optimised for size; the audio path (PluginProcessor.cpp,
        # which inlines the crossover and delay lines) keeps full -O3 speed.
        target_compile_options(${target} PUBLIC $<$<CONFIG:Debug>:-g -O0> $<$<CONFIG:Release>:-Os>)
        target_link_libraries(${target} PUBLIC juce::juce_recommended_lto_flags)
    else()
        target_link_libraries(${target} PUBLIC juce::juce_recommended_config_flags)
    endif()
endforeach()
if(TRIAD_SIZE_OPTIMISED AND NOT MSVC)
    set_source_files_properties(Source/PluginProcessor.cpp "${CMAKE_CURRENT_SOURCE_DIR}/Source/Stitch/LiveFx.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/Source/Stitch/LiveVerb.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/Source/Stitch/LiveFilter.cpp" PROPERTIES COMPILE_OPTIONS "$<$<CONFIG:Release>:-O3>")
endif()
if(APPLE)
    # Drop unreferenced code at link time.
    target_link_options(Triad INTERFACE $<$<CONFIG:Release>:LINKER:-dead_strip>)
    target_link_options(TriadTime INTERFACE $<$<CONFIG:Release>:LINKER:-dead_strip>)
    target_link_options(TriadSplit INTERFACE $<$<CONFIG:Release>:LINKER:-dead_strip>)
    target_link_options(TriadScanner PRIVATE $<$<CONFIG:Release>:LINKER:-dead_strip>)
elseif(NOT MSVC)
    foreach(target IN ITEMS Triad TriadTime TriadSplit TriadScanner)
        target_compile_options(${target} PUBLIC $<$<CONFIG:Release>:-ffunction-sections -fdata-sections>)
    endforeach()
    target_link_options(Triad INTERFACE $<$<CONFIG:Release>:LINKER:--gc-sections>)
    target_link_options(TriadTime INTERFACE $<$<CONFIG:Release>:LINKER:--gc-sections>)
    target_link_options(TriadSplit INTERFACE $<$<CONFIG:Release>:LINKER:--gc-sections>)
    target_link_options(TriadScanner PRIVATE $<$<CONFIG:Release>:LINKER:--gc-sections>)
endif()
foreach(format IN ITEMS VST3 AU)
    if(TARGET Triad_${format})
        add_dependencies(Triad_${format} TriadScanner)
        # <bundle>/Contents/MacOS (or x86_64-linux, x86_64-win) -> <bundle>/Contents/Helpers ("Triad Scanner.exe" on Windows)
        add_custom_command(TARGET Triad_${format} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Triad_${format}>/../Helpers"
            COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:TriadScanner>" "$<TARGET_FILE_DIR:Triad_${format}>/../Helpers/Triad Scanner${CMAKE_EXECUTABLE_SUFFIX}"
            VERBATIM)
    endif()
endforeach()
if(TRIAD_BUILD_TESTS)
    enable_testing()
    juce_add_plugin(TriadTestEffect COMPANY_NAME "Triad Tests" BUNDLE_ID "audio.thomasross.triad.testeffect" PLUGIN_MANUFACTURER_CODE Tsrt
        PLUGIN_CODE Ttfx PRODUCT_NAME "Triad Test Effect" FORMATS VST3
        IS_SYNTH FALSE COPY_PLUGIN_AFTER_BUILD FALSE)
    target_sources(TriadTestEffect PRIVATE Tests/TestEffect.cpp)
    target_compile_definitions(TriadTestEffect PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(TriadTestEffect PRIVATE juce::juce_audio_utils)
    # An instrument fixture: the effect list must never offer it.
    juce_add_plugin(TriadTestSynth COMPANY_NAME "Triad Tests" BUNDLE_ID "audio.thomasross.triad.testsynth" PLUGIN_MANUFACTURER_CODE Tsrt
        PLUGIN_CODE Ttsy PRODUCT_NAME "Triad Test Synth" FORMATS VST3
        IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE COPY_PLUGIN_AFTER_BUILD FALSE)
    target_sources(TriadTestSynth PRIVATE Tests/TestSynth.cpp)
    target_compile_definitions(TriadTestSynth PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(TriadTestSynth PRIVATE juce::juce_audio_utils)
    # A "plug-in" that crashes (or hangs) as soon as it is loaded: Triad must never load it itself.
    add_library(TriadCrashFixture MODULE Tests/CrashFixture.cpp)
    set_target_properties(TriadCrashFixture PROPERTIES PREFIX "" OUTPUT_NAME "Triad Crash Fixture")
    if(APPLE)
        set_target_properties(TriadCrashFixture PROPERTIES BUNDLE TRUE BUNDLE_EXTENSION vst3
            LIBRARY_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/fixtures>")
    elseif(WIN32)
        set_target_properties(TriadCrashFixture PROPERTIES SUFFIX ".vst3"
            LIBRARY_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/fixtures/Triad Crash Fixture.vst3/Contents/x86_64-win>")
    else()
        set_target_properties(TriadCrashFixture PROPERTIES SUFFIX ".so"
            LIBRARY_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}/fixtures/Triad Crash Fixture.vst3/Contents/${CMAKE_SYSTEM_PROCESSOR}-linux>")
    endif()
    juce_add_console_app(TriadTests PRODUCT_NAME "Triad Tests")
    target_sources(TriadTests PRIVATE Tests/Tests.cpp Source/TriadSplit.cpp Source/SplitLink.cpp)
    if(APPLE)
        target_sources(TriadTests PRIVATE Source/SplitLinkMac.mm Tests/PressKeyMac.mm)
    endif()
    target_compile_definitions(TriadTests PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(TriadTests PRIVATE Triad juce::juce_audio_utils juce::juce_dsp)
    add_dependencies(TriadTests TriadScanner TriadCrashFixture)
    # Development tool: the preset shapes and the generator's output as JSON (to look at them).
    juce_add_console_app(TriadShapeDump PRODUCT_NAME "Triad Shape Dump")
    target_sources(TriadShapeDump PRIVATE Tests/ShapeDump.cpp Source/Modulation.cpp Source/Generator.cpp Source/ShapeLibrary.cpp)
    target_compile_definitions(TriadShapeDump PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(TriadShapeDump PRIVATE juce::juce_core)
    # Stress test: hundreds of hosted effects, random edits while audio runs, many instances.
    juce_add_console_app(TriadStress PRODUCT_NAME "Triad Stress")
    target_sources(TriadStress PRIVATE Tests/Stress.cpp)
    if(APPLE)
        target_sources(TriadStress PRIVATE Tests/StressMac.mm)
        target_link_libraries(TriadStress PRIVATE "-framework OpenGL" "-framework AppKit" "-framework QuartzCore")
    endif()
    target_compile_definitions(TriadStress PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(TriadStress PRIVATE Triad juce::juce_audio_utils)
    add_dependencies(TriadStress TriadScanner TriadCrashFixture)
    if(WIN32)
        set_target_properties(TriadTests PROPERTIES OUTPUT_NAME "Triad Tests")
        set_target_properties(TriadStress PROPERTIES OUTPUT_NAME "Triad Stress")
        # The tests keep whole Triads (~150 KB each) on the stack; Windows' default 1 MB is too small for main().
        target_link_options(TriadTests PRIVATE "/STACK:67108864")
        target_link_options(TriadStress PRIVATE "/STACK:67108864")
    endif()
endif()
if(TRIAD_BUILD_MOCKUPS)
    # Tests/Mockups.cpp: the window in the states a mock-up needs, saved as pictures (Linux or Mac, no DAW).
    juce_add_console_app(TriadMockups PRODUCT_NAME "Triad Mockups")
    target_sources(TriadMockups PRIVATE Tests/Mockups.cpp Source/TriadSplit.cpp Source/SplitLink.cpp)
    if(UNIX AND NOT APPLE)   # the films' mouse: the X pointer, through XTest
        target_sources(TriadMockups PRIVATE Tests/MockPointer.cpp)
        target_link_libraries(TriadMockups PRIVATE X11 Xtst)
    endif()
    target_compile_definitions(TriadMockups PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(TriadMockups PRIVATE Triad juce::juce_audio_utils)
    # Tests/PresetKit.cpp: makes the factory presets, plays a sound through them and measures them.
    juce_add_console_app(TriadPresetKit PRODUCT_NAME "Triad Preset Kit")
    target_sources(TriadPresetKit PRIVATE Tests/PresetKit.cpp)
    target_compile_definitions(TriadPresetKit PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(TriadPresetKit PRIVATE Triad juce::juce_audio_utils)
    if(UNIX AND NOT APPLE)   # Tests/Promo.cpp: films of the real windows for posting, from a script
        juce_add_console_app(TriadPromo PRODUCT_NAME "Triad Promo")
        target_sources(TriadPromo PRIVATE Tests/Promo.cpp Tests/MockPointer.cpp)
        target_compile_definitions(TriadPromo PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1)
        target_link_libraries(TriadPromo PRIVATE Triad juce::juce_audio_utils X11 Xtst ${CMAKE_DL_LIBS})
    endif()
endif()

option(TRIAD_BUILD_LIVEFX_TESTS "The live effects against Sound Stitch's own (development)" OFF)
if(TRIAD_BUILD_LIVEFX_TESTS)
    juce_add_console_app(LiveFxTests PRODUCT_NAME "LiveFxTests")
    target_sources(LiveFxTests PRIVATE Tests/LiveFxTests.cpp Source/Stitch/LiveFx.cpp Source/Stitch/LiveVerb.cpp Source/Stitch/LiveFilter.cpp "${TRIAD_SS}/Source/Impulse.cpp")
    target_include_directories(LiveFxTests PRIVATE "${TRIAD_SS}/Source" "${TRIAD_SS}/Source/Triad")
    target_compile_definitions(LiveFxTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(LiveFxTests PRIVATE juce::juce_audio_formats juce::juce_dsp juce::juce_data_structures)
endif()
