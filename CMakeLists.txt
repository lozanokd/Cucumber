cmake_minimum_required(VERSION 3.22)
project(Pickle VERSION 1.1.0 LANGUAGES C CXX)


include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 9.0.7
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)


juce_add_binary_data(CucumberAssets SOURCES CucumberReference.png)
juce_add_plugin(Cucumber
  COMPANY_NAME "lozanokd"
  BUNDLE_ID "com.lozanokd.pickle"
  PLUGIN_MANUFACTURER_CODE LzKd
  PLUGIN_CODE Pikl
  PRODUCT_NAME "Pickle"
  DESCRIPTION "Randomized experimental synth instrument"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  FORMATS VST3 Standalone
  VST3_CATEGORIES Instrument Synth)
juce_generate_juce_header(Cucumber)
target_sources(Cucumber PRIVATE PluginProcessor.cpp PluginEditor.cpp)
target_compile_features(Cucumber PRIVATE cxx_std_17)
target_compile_definitions(Cucumber PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Cucumber PRIVATE CucumberAssets juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)cmake_minimum_required(VERSION 3.22)
project(Pickle VERSION 1.1.0 LANGUAGES C CXX)


include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 9.0.7
  GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)


juce_add_binary_data(CucumberAssets SOURCES CucumberReference.png)
juce_add_plugin(Cucumber
  COMPANY_NAME "lozanokd"
  BUNDLE_ID "com.lozanokd.pickle"
  PLUGIN_MANUFACTURER_CODE LzKd
  PLUGIN_CODE Pikl
  PRODUCT_NAME "Pickle"
  DESCRIPTION "Randomized experimental synth instrument"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  COPY_PLUGIN_AFTER_BUILD FALSE
  FORMATS VST3 Standalone
  VST3_CATEGORIES Instrument Synth)
juce_generate_juce_header(Cucumber)
target_sources(Cucumber PRIVATE PluginProcessor.cpp PluginEditor.cpp)
target_compile_features(Cucumber PRIVATE cxx_std_17)
target_compile_definitions(Cucumber PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Cucumber PRIVATE CucumberAssets juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

