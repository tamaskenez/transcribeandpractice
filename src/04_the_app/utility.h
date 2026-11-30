#pragma once

#include <meadow/cppext.h>

NODIS string copy_to_string(const std::u8string& x);

// This overload is the Windows(tm)-proof way to get the path as UTF-8 encoded std::string.
NODIS string copy_to_string(const fs::path& path);

NODIS string quoted_filename(const fs::path& path);
NODIS string quoted_path(const fs::path& path);
