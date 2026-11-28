#pragma once

#if !defined(__swift__)
  #include <meadow/evariant.h>
#endif

namespace msg
{
struct SetXY {
    int x, y;
};

struct Mirror {
};

#if !defined(__swift__)
EVARIANT_DECLARE_E_V(SetXY, Mirror)
#endif
} // namespace msg
