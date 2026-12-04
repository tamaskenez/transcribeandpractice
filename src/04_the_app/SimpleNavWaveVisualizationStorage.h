#pragma once

#include "Interval.h"
#include "app_interface/SimpleNavWaveVisualization.h"

struct SimpleNavWaveVisualizationStorage {
    int num_pixels_along_time, num_pixels_along_amp;
    Interval<double> first_last_item_time_sec; // Refer to min_amps_px, max_amps_px.
    double seconds_per_item;
    Interval<double> seconds_per_item_range;
    vector<float> min_amps_px, max_amps_px;

    bool operator==(const SimpleNavWaveVisualizationStorage&) const = default;

    NODIS SimpleNavWaveVisualization make_SimpleNavWaveVisualization() const;
};
