#pragma once

// UI-facing reads of the AppState fields, implemented in App.cpp. These are the only way the Swift UI sees the state.
// Each read also re-arms the field's out-of-date observer, so the next change triggers the matching UI callback
// (x_changed, ...) again.
namespace appstate
{
// The position (x, y) is in a canvas_size x canvas_size area, origin at the top-left corner.
constexpr int canvas_size = 256;
// A SetXY with a larger x alerts and sets x to 0.
constexpr int max_x = 100;

int x();
int y();
int sum();
} // namespace appstate

// The state itself is built from meadow's reactive nodes, which Swift doesn't import.
#if !defined(__swift__)
  #include <meadow/rse/ReactiveStateEngine.h>

struct AppState {
    ReactiveStateEngine rse;

    rse::Value<int> x{100};
    rse::Value<int> y{100};
    rse::Computed<int> sum;
    rse::Computed<rse::Timestamp> x_version, y_version;
};
#endif
