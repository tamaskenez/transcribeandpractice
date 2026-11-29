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

// Dragging the circle: pointer positions in canvas coordinates. The App keeps the point where the circle was
// grabbed under the pointer and clamps the position to the canvas.
struct DragBegin {
    int x, y;
};

struct DragMove {
    int x, y;
};

struct DragEnd {
};

#if !defined(__swift__)
EVARIANT_DECLARE_E_V(SetXY, Mirror, DragBegin, DragMove, DragEnd)
#endif
} // namespace msg
