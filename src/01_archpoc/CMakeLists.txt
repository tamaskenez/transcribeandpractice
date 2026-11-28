# Architecture proof of concept (see product_design/multiplatform_app_architecture.md).
add_executable(archpoc main.cpp)

add_executable(archpoc_test archpoc_test.cpp)
target_link_libraries(archpoc_test PRIVATE GTest::gtest_main)
gtest_discover_tests(archpoc_test)
