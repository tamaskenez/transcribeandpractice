# Reading audio files with FFmpeg.

add_library(mediaio STATIC
        mediaio.cpp
        mediaio.h
)
target_link_libraries(mediaio
        PUBLIC meadow::meadow
        PRIVATE ffmpeg::avformat ffmpeg::avcodec ffmpeg::swresample ffmpeg::avutil
)
target_include_directories(mediaio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(mediaio_test mediaio_test.cpp)
target_link_libraries(mediaio_test PRIVATE
        mediaio
        drwav::drwav
        GTest::gtest_main
)
target_compile_definitions(mediaio_test PRIVATE TESTING_OUTPUT_DIR="${TESTING_OUTPUT_DIR}")
copy_ffmpeg_dlls(mediaio_test)
gtest_discover_tests(mediaio_test)
