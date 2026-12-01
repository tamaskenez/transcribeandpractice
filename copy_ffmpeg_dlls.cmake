# On Windows, copies FFmpeg's DLLs next to the executable after each build of `target`, otherwise it can't start
# (exit code 0xc0000135). Does nothing on other platforms, which find the shared libraries through the RPATH.
# Call it from the directory which defines `target`, for each executable which links to mediaio.
#
# $<TARGET_RUNTIME_DLLS:...> can't be used: Conan's CMakeDeps looks for the DLLs by library name (avcodec.dll) but they
# are versioned (avcodec-63.dll), so it doesn't register them with the imported targets.
function(copy_ffmpeg_dlls target)
    if(NOT WIN32)
        return()
    endif()
    # Set by Conan's CMakeDeps in find_package(ffmpeg).
    foreach(config IN ITEMS DEBUG RELEASE)
        set(dlls_${config} "")
        foreach(dir IN LISTS ffmpeg_BIN_DIRS_${config})
            file(GLOB dlls "${dir}/*.dll")
            list(APPEND dlls_${config} ${dlls})
        endforeach()
        if(ffmpeg_BIN_DIRS_${config} AND NOT dlls_${config})
            message(FATAL_ERROR "No FFmpeg DLLs found in ${ffmpeg_BIN_DIRS_${config}}")
        endif()
    endforeach()
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<IF:$<CONFIG:Debug>,${dlls_DEBUG},${dlls_RELEASE}>"
            "$<TARGET_FILE_DIR:${target}>"
        COMMAND_EXPAND_LISTS
        VERBATIM
    )
endfunction()
