#include "SimpleNavWaveVisualizationStorage.h"

SimpleNavWaveVisualization SimpleNavWaveVisualizationStorage::make_SimpleNavWaveVisualization() const
{
    return SimpleNavWaveVisualization{
      .num_pixels_along_time = num_pixels_along_time,
      .num_pixels_along_amp = num_pixels_along_amp,
      .first_item_time_sec = first_last_item_time_sec.b,
      .last_item_time_sec = first_last_item_time_sec.e,
      .min_seconds_per_item = seconds_per_item_range.b,
      .max_seconds_per_item = seconds_per_item_range.e,
      .min_amps_px = std::span(min_amps_px),
      .max_amps_px = std::span(max_amps_px)
    };
}
