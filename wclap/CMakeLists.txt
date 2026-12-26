# CHOW Tape Model as a WCLAP, see circuit-forge/cmake/circuit-forge.cmake for the two configurations.
# Submodules it needs: chowdsp_utils and RTNeural (with its own, xsimd). Not JUCE or clap-juce-extensions, nor foleys_gui_magic: that is
# the free version in this folder, see NOTES.md.
cmake_minimum_required(VERSION 3.25)
project(chow-tape-model-wclap VERSION 2.11.4 LANGUAGES C CXX ASM)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="CHOWTapeModel" JucePlugin_Desc="CHOWTapeModel" JucePlugin_Manufacturer="chowdsp"
    JucePlugin_VersionString="${PROJECT_VERSION}" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=0
    JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
    JUCE_WEBCLAP_EXACT_SMOOTHING=1) # as in the original's JUCE: a very small change of a parameter starts the ramp again, too
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

set(ROOT "${CMAKE_CURRENT_LIST_DIR}/..")
set(MODULES_DIR "${ROOT}/Plugin/modules")
set(SRC "${ROOT}/Plugin/Source")
set(CHOWDSP "${MODULES_DIR}/chowdsp_utils/modules")
set(BUNDLE "${CMAKE_BINARY_DIR}/chow-tape-model.wclap")

# xsimd 9 has no WebAssembly, but SSE. Emscripten has these intrinsics on WebAssembly's 128 bit, as plain headers that
# wasi-sdk's clang takes as well. SSE4.1 is what the original is built for on Intel Macs.
set(SSE "${CIRCUIT_FORGE_ROOT}/.toolchains/emsdk-7.0.0/upstream/emscripten/system/include/compat")
foreach(header xmmintrin emmintrin pmmintrin tmmintrin smmintrin)
    file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/sse/${header}.h" CONTENT "#include \"${SSE}/${header}.h\"\n")
endforeach()

# patched(<file in Plugin/modules/> <copy, below PATCHED> <old> <new>...): the libraries are of the time of JUCE 6. A few lines of them
# don't compile with JUCE 8 or for the web. They are changed in copies, which find the files beside them through the include path.
set(PATCHED "${CMAKE_BINARY_DIR}/patched")
function(patched from to)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${MODULES_DIR}/${from}")
    file(READ "${MODULES_DIR}/${from}" text)
    math(EXPR last "${ARGC} - 1")
    if(ARGC GREATER 2)
        foreach(i RANGE 2 ${last} 2)
            math(EXPR j "${i} + 1")
            string(FIND "${text}" "${ARGV${i}}" position)
            if(position EQUAL -1)
                message(FATAL_ERROR "${from} has no \"${ARGV${i}}\"")
            endif()
            string(REPLACE "${ARGV${i}}" "${ARGV${j}}" text "${text}")
        endforeach()
    endif()
    set(before)
    if(EXISTS "${PATCHED}/${to}")
        file(READ "${PATCHED}/${to}" before)
    endif()
    if(NOT "${before}" STREQUAL "${text}")
        file(WRITE "${PATCHED}/${to}" "${text}")
    endif()
endfunction()

file(GLOB_RECURSE PRESETS "${SRC}/Presets/PresetConfigs/*.chowpreset")
file(GLOB STN_MODELS "${SRC}/Processors/Hysteresis/STN_Models/*.json")
set(RESOURCES ${PRESETS} ${STN_MODELS})
set(MODULES dsp/chowdsp_math dsp/chowdsp_dsp_data_structures dsp/chowdsp_filters dsp/chowdsp_dsp_utils plugin/chowdsp_parameters plugin/chowdsp_presets plugin/chowdsp_version)
set(AVAILABLE core simd math dsp_data_structures dsp_utils filters sources json listeners reflection parameters version presets plugin_base)
if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    foreach(asset gui.xml Background.svg cog-solid.svg knob.svg pointer.svg powerswitch.svg LeftArrow.svg RightArrow.svg
                  RobotoCondensed-Bold.ttf RobotoCondensed-Regular.ttf)
        list(APPEND RESOURCES "${SRC}/GUI/Assets/${asset}")
    endforeach()
    list(APPEND MODULES plugin/chowdsp_plugin_utils)
    list(APPEND AVAILABLE gui foleys plugin_utils)

    set(GUI chowdsp_utils/modules/gui/chowdsp_gui)
    set(WIDTH "juce::GlyphArrangement::getStringWidthInt")
    patched(${GUI}/chowdsp_gui.h chowdsp_gui/chowdsp_gui.h)
    patched(${GUI}/chowdsp_gui.cpp chowdsp_gui/chowdsp_gui.cpp)
    patched(${GUI}/InfoUtils/chowdsp_SystemInfo.h chowdsp_gui/InfoUtils/chowdsp_SystemInfo.h
        "#if JUCE_WINDOWS" "#if JUCE_WASM\n        return \"Web\";\n#elif JUCE_WINDOWS" "N/A" "WASM")
    patched(${GUI}/PluginComponents/chowdsp_InfoComp.h chowdsp_gui/PluginComponents/chowdsp_InfoComp.h)
    patched(${GUI}/PluginComponents/chowdsp_InfoComp.cpp chowdsp_gui/PluginComponents/chowdsp_InfoComp.cpp
        "g.getCurrentFont().getStringWidthFloat (totalStr)" "juce::GlyphArrangement::getStringWidth (g.getCurrentFont(), totalStr)"
        "font.getStringWidth (text)" "${WIDTH} (font, text)")
    patched(${GUI}/PluginComponents/chowdsp_TitleComp.cpp chowdsp_gui/PluginComponents/chowdsp_TitleComp.cpp
        "curFont.getStringWidth (text)" "${WIDTH} (curFont, text)")
    patched(${GUI}/PluginComponents/chowdsp_TooltipComp.cpp chowdsp_gui/PluginComponents/chowdsp_TooltipComp.cpp
        "font.getStringWidth (whitespace)" "${WIDTH} (font, whitespace)" "font.getStringWidth (name + \": \")" "${WIDTH} (font, name + \": \")")
    patched(${GUI}/Presets/chowdsp_PresetsComp.cpp chowdsp_gui/Presets/chowdsp_PresetsComp.cpp # not used: WebPresetsComp.h asks instead
        "NativeMessageBox::showMessageBox (" "NativeMessageBox::showMessageBoxAsync (" "cannot be undone.\")" "cannot be undone.\", nullptr, nullptr)")
endif()
circuit_forge_binary_data(BINARY_DATA BinaryData ${RESOURCES})
list(TRANSFORM MODULES REPLACE "(.+)/(.+)" "${CHOWDSP}/\\1/\\2/\\2.cpp")
list(TRANSFORM AVAILABLE REPLACE "(.+)" "JUCE_MODULE_AVAILABLE_chowdsp_\\1=1")

file(GLOB_RECURSE PROCESSORS "${SRC}/Processors/*.cpp")
add_library(chowtape_processor OBJECT "${SRC}/PluginProcessor.cpp" "${SRC}/Presets/PresetManager.cpp"
    "${SRC}/MixGroups/MixGroupsController.cpp" "${SRC}/MixGroups/MixGroupsSharedData.cpp"
    "${SRC}/GUI/Visualizers/TapeScope.cpp" "${SRC}/GUI/Visualizers/LightMeter.cpp" ${PROCESSORS} ${MODULES} ${BINARY_DATA})
target_include_directories(chowtape_processor PUBLIC "${CMAKE_BINARY_DIR}/sse" "${CMAKE_CURRENT_LIST_DIR}/shim"
    "${CMAKE_CURRENT_LIST_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/generated" "${SRC}"
    "${CHOWDSP}/common" "${CHOWDSP}/dsp" "${CHOWDSP}/gui" "${CHOWDSP}/plugin"
    "${MODULES_DIR}/RTNeural" "${MODULES_DIR}/RTNeural/modules/xsimd/include")
target_compile_definitions(chowtape_processor PUBLIC ${AVAILABLE}
    FOLEYS_SHOW_GUI_EDITOR_PALLETTE=0 FOLEYS_ENABLE_BINARY_DATA=1 FOLEYS_ENABLE_TOOLTIP_WINDOW=0
    USE_XSIMD=1 RTNEURAL_USE_XSIMD=1 RTNEURAL_DEFAULT_ALIGNMENT=16
    __SSE__=1 __SSE2__=1 __SSE3__=1 __SSSE3__=1 __SSE4_1__=1)
target_compile_options(chowtape_processor PRIVATE -w)
target_link_libraries(chowtape_processor PUBLIC circuit_forge_juce)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    target_sources(chowtape_processor PRIVATE "${PATCHED}/chowdsp_gui/chowdsp_gui.cpp")
    target_include_directories(chowtape_processor BEFORE PUBLIC "${PATCHED}")
    target_include_directories(chowtape_processor PUBLIC "${CHOWDSP}/gui/chowdsp_gui" "${CHOWDSP}/gui/chowdsp_gui/PluginComponents"
        "${CHOWDSP}/gui/chowdsp_gui/Presets")
    target_compile_definitions(chowtape_processor PUBLIC JUCE_MODULE_AVAILABLE_foleys_gui_magic=1)
    set(FONTS "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans.ttf" "${CIRCUIT_FORGE}/.toolchains/fonts/DejaVuSans-Bold.ttf")
    circuit_forge_binary_data(WEB_FONTS WebFonts ${FONTS})
    add_executable(chowtape_editor editor.cpp "${SRC}/GUI/ModulatableSlider.cpp" "${SRC}/GUI/MyLNF.cpp" "${SRC}/GUI/OversamplingMenu.cpp"
        "${SRC}/GUI/SettingsButton.cpp" "${SRC}/GUI/TitleComp.cpp" "${SRC}/GUI/TooltipComp.cpp" "${SRC}/GUI/WowFlutterMenu.cpp"
        "${SRC}/GUI/OnOff/OnOffManager.cpp" "${SRC}/GUI/OnOff/PowerButton.cpp" "${SRC}/GUI/Visualizers/MixGroupViz.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/foleys_gui_magic/foleys_gui_magic.cpp" ${WEB_FONTS})
    target_compile_options(chowtape_editor PRIVATE -w)
    target_link_libraries(chowtape_editor PRIVATE chowtape_processor)
    circuit_forge_editor(chowtape_editor BUNDLE "${BUNDLE}" PAGE "${CMAKE_CURRENT_LIST_DIR}/index.html")
else()
    target_compile_definitions(chowtape_processor PUBLIC CHOWTAPE_HEADLESS=1)
    target_include_directories(chowtape_processor BEFORE PUBLIC "${CMAKE_CURRENT_LIST_DIR}/shim/headless")
    add_executable(chowtape_module module.cpp "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    target_link_libraries(chowtape_module PRIVATE chowtape_processor)
    circuit_forge_module(chowtape_module BUNDLE "${BUNDLE}")
    add_custom_command(TARGET chowtape_module POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy "${ROOT}/LICENSE" "${BUNDLE}/LICENSE" VERBATIM)
endif()
