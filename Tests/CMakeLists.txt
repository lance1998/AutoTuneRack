cmake_minimum_required(VERSION 3.22)

project(AutoTuneTests VERSION 1.0.0)

# Add console app for unit testing
juce_add_console_app(AutoTuneTestsRunner
    PRODUCT_NAME "AutoTune Tests"
    VERSION "1.0.0"
)

# Source files
target_sources(AutoTuneTestsRunner PRIVATE
    dsp/ScaleMapper_test.cpp
    ../Source/dsp/ScaleMapper.cpp
    Main.cpp
)

target_include_directories(AutoTuneTestsRunner PRIVATE ../Source)

target_compile_definitions(AutoTuneTestsRunner PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_STD_MUTEX=1
    JUCE_USE_STD_ATOMIC=1
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(AutoTuneTestsRunner PRIVATE
    juce::juce_core
    juce::juce_graphics
    juce::juce_gui_basics
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# Setup command to run tests automatically when built
add_custom_command(TARGET AutoTuneTestsRunner POST_BUILD
    COMMAND $<TARGET_FILE:AutoTuneTestsRunner>
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
