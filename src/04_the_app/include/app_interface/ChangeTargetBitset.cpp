#include "ChangeTargetBitset.h"

#include <magic_enum/magic_enum.hpp>

std::string to_string(ChangeTargetBitset x)
{
    std::string r;
    for (auto v : magic_enum::enum_values<ChangeTargetBitset>()) {
        if (x & v) {
            if (!r.empty()) {
                r += "|";
            }
            r += magic_enum::enum_name(v);
        }
    }
    return r;
}
