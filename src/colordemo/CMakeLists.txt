# SwiftUI app demonstrating the macOS dynamic system colors in the different appearances.

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Sources/*.swift")
add_executable(ColorDemo MACOSX_BUNDLE ${SOURCES})
set_target_properties(ColorDemo PROPERTIES
    Swift_LANGUAGE_VERSION 6
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist"
)
target_compile_options(ColorDemo PRIVATE
        -parse-as-library # The entry point is an @main type, not main.swift.
)
