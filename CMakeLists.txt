cmake_minimum_required(VERSION 3.22)

project(AutoTunePlugin VERSION 1.0.0)

# ── JUCE ──────────────────────────────────────────────────────────────────
add_subdirectory(third_party/JUCE)

# ── 插件目标 ───────────────────────────────────────────────────────────────
juce_add_plugin(AutoTuneRack
    COMPANY_NAME            "OpenAudio"
    PLUGIN_MANUFACTUR_CODE  Oatu
    PLUGIN_CODE             Atun
    FORMATS                 VST3 Standalone
    PRODUCT_NAME            "AutoTuneRack"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES        "Pitch Shift|Restoration"
    VST3_NUM_IO_BUSES      1 1
    DESCRIPTION            "Real-time pitch correction plugin with natural and robotic effects"
    VERSION                "1.0.0")

# ── 源文件 ─────────────────────────────────────────────────────────────────
target_sources(AutoTuneRack PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/dsp/PitchDetector.cpp
    Source/dsp/ScaleMapper.cpp
    Source/dsp/PsolaPitchShifter.cpp
    Source/dsp/FormantCorrector.cpp
    Source/dsp/Autotuner.cpp)

target_include_directories(AutoTuneRack PRIVATE Source)

# ── 编译选项 ───────────────────────────────────────────────────────────────
if(MSVC)
    target_compile_options(AutoTuneRack PRIVATE /utf-8)
endif()

target_compile_definitions(AutoTuneRack PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_STD_MUTEX=1
    JUCE_USE_STD_ATOMIC=1
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(AutoTuneRack PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# ── Tests ──────────────────────────────────────────────────────────────────
add_subdirectory(Tests)
