# Command-line tool, dumps the macOS system colors into C++ source files. Run it manually, see main.swift.

add_executable(ColorExport main.swift)
set_target_properties(ColorExport PROPERTIES Swift_LANGUAGE_VERSION 6)
