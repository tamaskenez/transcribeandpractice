# The C++ core of the app: AppState and App (see product_design/multiplatform_app_architecture.md).

add_library(the_app STATIC
        App.cpp
        App.h
        AppState.h
        UI.h
        appmsg.h
        ${APP_CONSTANTS_CPP_INCLUDE_DIR}/AppConstants.h
)
target_link_libraries(the_app PUBLIC meadow::meadow)
target_include_directories(the_app PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${APP_CONSTANTS_CPP_INCLUDE_DIR})

add_executable(the_app_test the_app_test.cpp)
target_link_libraries(the_app_test PRIVATE
        the_app
        GTest::gtest_main
)
gtest_discover_tests(the_app_test)
