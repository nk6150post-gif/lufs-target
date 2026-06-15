cmake_minimum_required(VERSION 3.22)

project(LufsTarget VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# Fetch JUCE automatically (no manual download needed).
# Requires internet access on FIRST configure; it is cached afterwards.
# ---------------------------------------------------------------------------
include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4          # pin to a known-good release
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# ---------------------------------------------------------------------------
# Plugin target
# ---------------------------------------------------------------------------
juce_add_plugin(LufsTarget
    COMPANY_NAME            "YourName"
    PLUGIN_MANUFACTURER_CODE Ynme           # 4 chars, exactly one upper
    PLUGIN_CODE             Luft            # unique 4 chars
    FORMATS                 VST3 Standalone
    PRODUCT_NAME            "LUFS Target"
    IS_SYNTH                FALSE
    NEEDS_MIDI_INPUT        FALSE
    NEEDS_MIDI_OUTPUT       FALSE
    IS_MIDI_EFFECT          FALSE
    # Auto-copy .vst3 to the system folder on a local machine, but NOT on CI
    # (the runner's system folder isn't the target and may be read-only).
    COPY_PLUGIN_AFTER_BUILD $<NOT:$<BOOL:$ENV{CI}>>
)

juce_generate_juce_header(LufsTarget)

target_sources(LufsTarget PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/LoudnessMeter.cpp
)

target_compile_definitions(LufsTarget PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(LufsTarget PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
