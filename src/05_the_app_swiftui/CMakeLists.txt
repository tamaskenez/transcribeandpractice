# SwiftUI frontend of the app (C++ core in src/04_the_app), as a macOS .app bundle.

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Sources/*.swift")
add_executable(TheAppSwiftUI MACOSX_BUNDLE ${SOURCES} ${APP_CONSTANTS_SWIFT_FILE})
# Info.plist.in is filled in by CMake from the APPCONST_* variables (src/app_constants.json).
set_target_properties(TheAppSwiftUI PROPERTIES
    Swift_LANGUAGE_VERSION 6
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in"
)
# LINK_ONLY: the usage requirements of the_app (meadow's -D flags etc.) are not meant for swiftc.
target_link_libraries(TheAppSwiftUI PRIVATE $<LINK_ONLY:the_app>)
# module.modulemap in this directory exposes the App's C++ headers to Swift as `import TheApp`.
target_include_directories(TheAppSwiftUI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(TheAppSwiftUI PRIVATE
        -parse-as-library # The entry point is an @main type, not main.swift.
        -cxx-interoperability-mode=default
        "SHELL:-Xcc -std=c++${CMAKE_CXX_STANDARD}"
)
