# The C++ core of the app: AppState and App (see product_design/multiplatform_app_architecture.md).

file(GLOB_RECURSE all_sources CONFIGURE_DEPENDS *.h *.cpp)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${all_sources})

set(sources ${all_sources})
list(FILTER sources EXCLUDE REGEX "/test/")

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
target_include_directories(the_app
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${APP_CONSTANTS_CPP_INCLUDE_DIR}
)

add_subdirectory(test)
