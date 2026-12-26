juce_add_plugin(Dissidence
    VERSION 0.1.0
    COMPANY_NAME "Melancholy Dolphin"
    BUNDLE_ID com.melancholydolphin.dissidence
    PLUGIN_MANUFACTURER_CODE Mdph
    PLUGIN_CODE DsDc
    PRODUCT_NAME "Amp-Dissidence"
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Distortion
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Dissidence PRIVATE Source/Processor.cpp Source/Panel.cpp)
target_compile_features(Dissidence PRIVATE cxx_std_20)
target_compile_definitions(Dissidence PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Dissidence PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags)

option(DISSIDENCE_TESTS "Build Dissidence verification tools" OFF)
if(DISSIDENCE_TESTS)
    add_executable(DissidenceChecks Tests/Checks.cpp)
    target_compile_features(DissidenceChecks PRIVATE cxx_std_20)
    target_link_libraries(DissidenceChecks PRIVATE Dissidence)
    target_include_directories(DissidenceChecks PRIVATE $<TARGET_PROPERTY:Dissidence,INCLUDE_DIRECTORIES>)
    target_compile_definitions(DissidenceChecks PRIVATE $<TARGET_PROPERTY:Dissidence,COMPILE_DEFINITIONS>)

    juce_add_console_app(DissidenceHost VERSION 0.1.0 PRODUCT_NAME "DissidenceHost")
    target_sources(DissidenceHost PRIVATE Tests/Host.cpp)
    target_compile_features(DissidenceHost PRIVATE cxx_std_20)
    target_compile_definitions(DissidenceHost PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(DissidenceHost PRIVATE juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
if(MSVC)
    foreach(t Dissidence DissidenceChecks DissidenceHost)
        if(TARGET ${t})
            target_compile_options(${t} PRIVATE /MP4 /utf-8)
        endif()
    endforeach()
endif()
