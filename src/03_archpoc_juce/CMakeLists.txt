# JUCE frontend of the architecture proof of concept (src/01_archpoc).

juce_add_gui_app(ArchPocJuce
    PRODUCT_NAME "ArchPoc JUCE"
    VERSION 0.1
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE
)

file(GLOB sources CONFIGURE_DEPENDS *.h *.cpp)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${sources})
target_sources(ArchPocJuce PRIVATE ${sources})

target_compile_definitions(ArchPocJuce
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:ArchPocJuce,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:ArchPocJuce,JUCE_VERSION>"
)

target_link_libraries(ArchPocJuce
    PRIVATE
        archpoc_app
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
