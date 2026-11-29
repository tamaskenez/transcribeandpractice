# SwiftUI frontend of the architecture proof of concept (src/01_archpoc), as a macOS .app bundle.

# The C++ side of the shell: implements the C++ UI interface by forwarding to Swift callbacks.
add_library(archpoc_swiftui_shell STATIC
        shell/AppShell.cpp
        shell/AppShell.h
)
# The modulemap in shell/ exposes AppShell.h to Swift as `import ArchPocShell`; AppShell.h includes
# headers from 01_archpoc, so both directories are needed on the include path.
target_include_directories(archpoc_swiftui_shell PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/shell
        ${PROJECT_SOURCE_DIR}/src/01_archpoc
)
# PRIVATE: the usage requirements of archpoc_app (meadow's -D flags etc.) are not meant for swiftc.
# It's still linked to the executable, static libraries propagate their link dependencies.
target_link_libraries(archpoc_swiftui_shell PRIVATE archpoc_app)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Sources/*.swift")
add_executable(ArchPocSwiftUI MACOSX_BUNDLE ${SOURCES})
set_target_properties(ArchPocSwiftUI PROPERTIES
    Swift_LANGUAGE_VERSION 6
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist"
)
target_link_libraries(ArchPocSwiftUI PRIVATE archpoc_swiftui_shell)
target_compile_options(ArchPocSwiftUI PRIVATE
        -parse-as-library # The entry point is an @main type, not main.swift.
        -cxx-interoperability-mode=default
        "SHELL:-Xcc -std=c++${CMAKE_CXX_STANDARD}"
)
