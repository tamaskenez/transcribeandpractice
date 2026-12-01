# The C++ core of the app: AppState and App (see product_design/multiplatform_app_architecture.md).

file(GLOB_RECURSE all_sources CONFIGURE_DEPENDS *.h *.cpp)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${all_sources})

set(test_filename_regex "/[^/]*_test[_.][^/]*$")
set(sources ${all_sources})
list(FILTER sources EXCLUDE REGEX "${test_filename_regex}")
set(test_sources ${all_sources})
list(FILTER test_sources INCLUDE REGEX "${test_filename_regex}")

add_library(the_app STATIC
        ${sources}
        ${APP_CONSTANTS_CPP_INCLUDE_DIR}/AppConstants.h
)
target_link_libraries(the_app
        PUBLIC
            meadow::meadow
        PRIVATE
            mediaio
)
target_include_directories(the_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${APP_CONSTANTS_CPP_INCLUDE_DIR})

add_executable(the_app_test ${test_sources})
target_link_libraries(the_app_test PRIVATE
        the_app
        GTest::gtest_main
        magic_enum::magic_enum
)
target_compile_definitions(the_app_test PRIVATE
    TEST_DATA_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/test_data\")
copy_ffmpeg_dlls(the_app_test)
gtest_discover_tests(the_app_test)
