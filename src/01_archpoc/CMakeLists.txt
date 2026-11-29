# Architecture proof of concept (see product_design/multiplatform_app_architecture.md).

add_library(archpoc_app STATIC
        App.cpp
        App.h
        AppState.h
        UI.h
        appmsg.h
)
target_link_libraries(archpoc_app PUBLIC meadow::meadow)
target_include_directories(archpoc_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(archpoc_test archpoc_test.cpp)
target_link_libraries(archpoc_test PRIVATE
        archpoc_app
        GTest::gtest_main
)
gtest_discover_tests(archpoc_test)
