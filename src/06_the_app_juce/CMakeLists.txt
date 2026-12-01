# JUCE frontend of the app (C++ core in src/04_the_app).

# The product name is the name of the executable / bundle file. The name the user sees comes from app_constants.json: in
# the windows from appconst::app_name, on macOS in the application menu from the bundle name set here.
# CDATA instead of APPCONST_app_name_XML: CMake would split the argument at the semicolon of &amp;.
# The bundle id differs from the SwiftUI frontend's, so that macOS can tell the two apps apart.
juce_add_gui_app(TheAppJuce
    PRODUCT_NAME "TheAppJuce"
    VERSION "${APPCONST_version}"
    BUILD_VERSION "${APPCONST_build_number}"
    BUNDLE_ID "${APPCONST_bundle_id}.juce"
    PLIST_TO_MERGE "<plist><dict><key>CFBundleName</key><string><![CDATA[${APPCONST_app_name}]]></string><key>CFBundleDisplayName</key><string><![CDATA[${APPCONST_app_name}]]></string></dict></plist>"
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE
)

file(GLOB sources CONFIGURE_DEPENDS *.h *.cpp)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${sources})
target_sources(TheAppJuce PRIVATE ${sources})

target_compile_definitions(TheAppJuce
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)

target_link_libraries(TheAppJuce
    PRIVATE
        the_app
        mediaio # Only for the list of supported file formats.
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

copy_ffmpeg_dlls(TheAppJuce)
