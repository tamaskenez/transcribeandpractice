cmake_minimum_required(VERSION 3.31)

set(CMAKE_OSX_DEPLOYMENT_TARGET "26.0" CACHE STRING "Minimum macOS version")

# C: required by JUCE.
project(TranscribeAndPractice LANGUAGES C CXX)

# The Swift prototype and SwiftUI frontends are macOS-only.
if(APPLE)
    enable_language(Swift)
    # The Xcode generator ignores the targets' Swift_LANGUAGE_VERSION property and defaults to Swift 4 without this.
    set(CMAKE_Swift_LANGUAGE_VERSION 6)
endif()

# Conan 2.x CMakeDeps creates per-config targets (CONAN_LIB::*_RELEASE/_DEBUG) with only
# IMPORTED_LOCATION_<CONFIG> set. CMake 4.x validates all imported targets at configure
# time, erroring on missing locations for other configs. Setting CMP0111 OLD turns this
# back into a warning — Conan's config files select the correct variant at link time.
cmake_policy(SET CMP0111 OLD)

if(NOT CMAKE_PREFIX_PATH)
    set(CMAKE_PREFIX_PATH "${PROJECT_SOURCE_DIR}/_d")
endif()
# CMake always sets a platform default (e.g. /usr/local) before this point, so test whether it's still that default.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${PROJECT_SOURCE_DIR}/_i" CACHE PATH "Install path prefix" FORCE)
endif()
message(STATUS "CMAKE_INSTALL_PREFIX: ${CMAKE_INSTALL_PREFIX}")

option(TAP_BUILD_ARCHPOC "Build the architecture proof of concept (src/0[123]_archpoc*)" ON)
option(TAP_BUILD_PROTOTYPE "Build the Swift prototype (macOS only)" ON)

enable_testing()
set(CMAKE_GTEST_DISCOVER_TESTS_DISCOVERY_MODE PRE_TEST)

# Keep in sync with cppstd in 1_build_conan.sh.
# C++26 for GCC: libstdc++ provides std::inplace_vector only in C++26 mode.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(CMAKE_CXX_STANDARD 26)
else()
    set(CMAKE_CXX_STANDARD 23)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Sources are UTF-8 (e.g. the generated AppConstants.h). Clang and GCC assume that already, MSVC uses the system code
# page otherwise.
if(MSVC)
    add_compile_options($<$<COMPILE_LANGUAGE:C,CXX>:/utf-8>)
endif()

# We don't use C++20 modules. With scanning on, CMake 4.5 + Ninja + GCC 16 builds a synthesized `import std` target from
# libstdc++'s bits/std.cc, which fails with our -Wundef -Werror.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

set_property(GLOBAL PROPERTY USE_FOLDERS YES)

find_package(GTest REQUIRED CONFIG)
include(GoogleTest) # gtest_discover_tests()
find_package(magic_enum REQUIRED CONFIG)
find_package(readerwriterqueue REQUIRED CONFIG)
find_package(concurrentqueue REQUIRED CONFIG)
find_package(pocketfft REQUIRED CONFIG)
find_package(absl REQUIRED CONFIG)
find_package(drwav REQUIRED CONFIG)
find_package(glaze REQUIRED CONFIG)
find_package(fmt REQUIRED CONFIG)
find_package(ffmpeg REQUIRED CONFIG)
include(copy_ffmpeg_dlls.cmake)

# The SHA abbreviated to at least 7 characters (more if needed to be unique), with "-dirty" appended if the working
# tree has uncommitted changes (untracked files don't count). --exclude="*": no tags, only the SHA. Captured at
# configure time, so it's stale until CMake re-runs.
find_package(Git REQUIRED)
execute_process(
    COMMAND ${GIT_EXECUTABLE} describe --always --dirty --abbrev=7 --exclude=*
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
    OUTPUT_VARIABLE GIT_SHA
    OUTPUT_STRIP_TRAILING_WHITESPACE
    COMMAND_ERROR_IS_FATAL ANY
)
message(STATUS "GIT_SHA: ${GIT_SHA}")

set(TESTING_OUTPUT_DIR "${PROJECT_SOURCE_DIR}/_o")
file(MAKE_DIRECTORY ${TESTING_OUTPUT_DIR})

# Before compiler_warnings.cmake, so JUCE's own targets don't get our warning flags. SYSTEM: JUCE's include directories
# are system ones for us, so its headers don't trigger our warnings. EXCLUDE_FROM_ALL: also skips JUCE's install rules
# (its modules and CMake package), the targets we use still get built.
add_subdirectory(_submodules/JUCE SYSTEM EXCLUDE_FROM_ALL)

include(compiler_warnings.cmake)

set(CMAKE_COMPILE_WARNING_AS_ERROR 1)

add_subdirectory(_submodules/meadow)
if(APPLE AND TAP_BUILD_PROTOTYPE)
    add_subdirectory(prototype)
endif()
add_subdirectory(src/mediaio)
if(TAP_BUILD_ARCHPOC)
    add_subdirectory(src/01_archpoc)
    if(APPLE)
        add_subdirectory(src/02_archpoc_swiftui)
    endif()
    add_subdirectory(src/03_archpoc_juce)
endif()
include(src/app_constants.cmake)
add_subdirectory(src/04_the_app)
if(APPLE)
    add_subdirectory(src/05_the_app_swiftui)
    add_subdirectory(src/colordemo)
    add_subdirectory(src/colorexport)
endif()
add_subdirectory(src/06_the_app_juce)

include(suppress_juce_source_warnings.cmake)
