#include "utility.h"

string copy_to_string(const std::u8string& x)
{
    return string(x.begin(), x.end());
}

string copy_to_string(const fs::path& path)
{
    return copy_to_string(path.u8string());
}

string quoted_filename(const fs::path& path)
{
    return format("“{}”", copy_to_string(path.filename()));
}

string quoted_path(const fs::path& path)
{
    return format("“{}”", copy_to_string(path));
}

fs::path path_from_string(string_view sv)
{
    return fs::path(std::u8string(sv.begin(), sv.end()));
}
