#pragma once

#include <span>

struct SimpleNavWaveVisualization {
    int num_pixels_along_time, num_pixels_along_amp;
    double first_item_time_sec, last_item_time_sec;    // Refer to min_amps_px, max_amps_px.
    double min_seconds_per_item, max_seconds_per_item; // The zoom range this data is intended for.
    // min_amps_px and max_amps_px give
    // - y coordinate (positive upwards) for horizontal time, in pixels
    // - x coordinate (positive rightwards) for vertical time, in pixels
    // min_amps_px and max_amps_px define the lower and upper boundaries of the outline of the wave
    // (lower/upper in horizontal time).
    // The spans are valid until the next get_*_nav_wave_visualization call.
    std::span<const float> min_amps_px, max_amps_px;
};
