#pragma once

// The position (x, y) is in a canvas_size x canvas_size area, origin at the top-left corner.
constexpr int canvas_size = 256;

struct AppState {
    int x = 100;
    int y = 100;
    int sum = x + y;
};
