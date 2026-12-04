file(GLOB_RECURSE test_sources CONFIGURE_DEPENDS *.h *.cpp)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${test_sources})

add_executable(the_app_test ${test_sources})
target_link_libraries(the_app_test PRIVATE
        the_app
        GTest::gtest_main
        magic_enum::magic_enum
)
target_compile_definitions(the_app_test PRIVATE
        TEST_DATA_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/../test_data\")
copy_ffmpeg_dlls(the_app_test)
gtest_discover_tests(the_app_test)
