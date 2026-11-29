# SwiftUI frontend of the architecture proof of concept (src/01_archpoc), as a macOS .app bundle.

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Sources/*.swift")
add_executable(ArchPocSwiftUI MACOSX_BUNDLE ${SOURCES})
set_target_properties(ArchPocSwiftUI PROPERTIES
    Swift_LANGUAGE_VERSION 6
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist"
)
# LINK_ONLY: the usage requirements of archpoc_app (meadow's -D flags etc.) are not meant for swiftc.
target_link_libraries(ArchPocSwiftUI PRIVATE $<LINK_ONLY:archpoc_app>)
# module.modulemap in this directory exposes the App's C++ headers to Swift as `import ArchPoc`.
target_include_directories(ArchPocSwiftUI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(ArchPocSwiftUI PRIVATE
        -parse-as-library # The entry point is an @main type, not main.swift.
        -cxx-interoperability-mode=default
        "SHELL:-Xcc -std=c++${CMAKE_CXX_STANDARD}"
)
