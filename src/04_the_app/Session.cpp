#include "Session.h"

namespace
{
bool mono_audio_for_nav_modifier(Session* s, vector<float>& x)
{
    const bool was_empty = x.empty();
    x.clear();

    if (s->audio_buffer.channels.empty() || s->audio_buffer.num_frames() == 0) {
        return !was_empty;
    }

    x.reserve(s->audio_buffer.num_frames());

    if (s->audio_buffer.channels.size() == 1) {
        assert(s->stereo_mix.get() == StereoMix::L);
        x = s->audio_buffer.channels[0];
        return true;
    }

    switch (s->stereo_mix.get()) {
    case StereoMix::L:
        x = s->audio_buffer.channels[0];
        break;
    case StereoMix::R:
        x = s->audio_buffer.channels[1];
        break;
    case StereoMix::M:
        for (auto [l, r] : vi::zip(s->audio_buffer.channels[0], s->audio_buffer.channels[1])) {
            x.emplace_back((l + r) / 2.0f);
        }
        break;
    case StereoMix::S:
        for (auto [l, r] : vi::zip(s->audio_buffer.channels[0], s->audio_buffer.channels[1])) {
            x.emplace_back((l - r) / 2.0f);
        }
        break;
    }
    return true;
}

// Recomputes SimpleNavWaveVisualizationStorage but only if needed:
// - Checks what's already stored, what's needed now (according to view range / zoom)
// - changed mono_audio_for_nav forces recomputation
bool simple_nav_wave_visualization_storage_modifier(
  Session* s, optional<SimpleNavWaveVisualizationStorage>& simple_nav_wave_visualization_storage
)
{
    const auto time_view_sec = s->nav_wave.time_view_sec.get();
    const auto time_view_length = time_view_sec.length();
    assert(
      s->nav_wave.num_pixels_along_time.get() >= 0 || s->nav_wave.num_pixels_along_amp.get() >= 0
      || time_view_length >= 0
    );

    // Check if we need to set zero length storage.
    if (s->nav_wave.num_pixels_along_time.get() <= 0 || s->nav_wave.num_pixels_along_amp.get() <= 0
        || time_view_length <= 0) {
        // Make empty storage and compare.
        const auto empty_storage = SimpleNavWaveVisualizationStorage{
          .num_pixels_along_time = s->nav_wave.num_pixels_along_time.get(),
          .num_pixels_along_amp = s->nav_wave.num_pixels_along_amp.get(),
          .first_last_item_time_sec = Interval<double>{time_view_sec.b, time_view_sec.b},
          .seconds_per_item = 1.0,
          .seconds_per_item_range = Interval<double>{0.0, INFINITY},
          .min_amps_px = {0.0f},
          .max_amps_px = {0.0f}
        };
        if (simple_nav_wave_visualization_storage == empty_storage) {
            return false;
        }
        simple_nav_wave_visualization_storage = empty_storage;
        return true;
    }

    // Compute the zoom level we would return the data in.
    const auto samples_in_nav = s->nav_wave.time_view_sec.get().length() * s->audio_buffer.sample_rate;
    const auto pixels_in_nav = s->nav_wave.num_pixels_along_time.get();
    int optimal_power_of_two_zoom_samples_per_item;
    if (samples_in_nav <= pixels_in_nav) {
        optimal_power_of_two_zoom_samples_per_item = 1;
    } else {
        optimal_power_of_two_zoom_samples_per_item = 1
                                                  << ifloor<int>(log2(samples_in_nav / ifcast<double>(pixels_in_nav)));
    }
    const auto optimal_power_of_two_zoom_seconds_per_item =
      ifcast<double>(optimal_power_of_two_zoom_samples_per_item) / ifcast<double>(s->audio_buffer.sample_rate);

    constexpr auto k_time_epsilon = 1e-6;

    // Check if the current storage is fine.
    const auto mono_audio_timestamp = s->mono_audio_for_nav.update_if_needed_get_timestamp();
    const auto st_timestamp = s->rse.get_timestamp_of_node_being_updated();
    if (
      const auto& st = simple_nav_wave_visualization_storage;
      st && mono_audio_timestamp <= st_timestamp // mono audio is not newer than us
    ) {
        if (st->num_pixels_along_time == s->nav_wave.num_pixels_along_time.get()
            && st->num_pixels_along_amp == s->nav_wave.num_pixels_along_amp.get()
            // Stored data must include current view range with a margin.
            // The margin doesn't make too much sense this way, it would if the new data were
            // calculated asynchronously.
            && contained_by_with_margin(time_view_sec, st->first_last_item_time_sec, time_view_length * 0.25)
            // Check if zoom level is good.
            && contains_epsilon(
              st->seconds_per_item_range, optimal_power_of_two_zoom_seconds_per_item, k_time_epsilon
            )) {
            return false;
        }
    }

    // New time range to compute the new items in
    auto new_time_range_sec = Interval<double>{time_view_sec.b - time_view_length, time_view_sec.e + time_view_length};
    const auto first_item_ix_in_buffer = ifloor<int>(new_time_range_sec.b / optimal_power_of_two_zoom_seconds_per_item);
    const auto last_item_ix_in_buffer = iceil<int>(new_time_range_sec.e / optimal_power_of_two_zoom_seconds_per_item);
    new_time_range_sec = Interval<double>{
      first_item_ix_in_buffer * optimal_power_of_two_zoom_seconds_per_item,
      last_item_ix_in_buffer * optimal_power_of_two_zoom_seconds_per_item
    };
    const auto num_items = iicast<size_t>(last_item_ix_in_buffer - first_item_ix_in_buffer + 1);
    const auto first_sample_ix = first_item_ix_in_buffer * optimal_power_of_two_zoom_samples_per_item;

    const auto& mono_mix = s->mono_audio_for_nav.get();
    const auto compute_min_max = [&mono_mix](int first_sample_ix_arg, int last_sample_ix_arg) {
        if (mono_mix.empty()) {
            return pair(0.0f, 0.0f);
        }
        assert(first_sample_ix_arg <= last_sample_ix_arg);
        float mi = 0, ma = 0;
        const auto sample_ix_begin = sucast(clamp(first_sample_ix_arg, 0, iicast<int>(mono_mix.size()) - 1));
        const auto sample_ix_end = sucast(clamp(last_sample_ix_arg + 1, 0, iicast<int>(mono_mix.size()) - 1));
        for (size_t sample_ix = sample_ix_begin; sample_ix < sample_ix_end; ++sample_ix) {
            const auto sample = mono_mix[sample_ix];
            if (sample < mi) {
                mi = sample;
            } else if (ma < sample) {
                ma = sample;
            }
        }
        return pair(mi, ma);
    };

    vector<float> mis, mas;
    mis.reserve(num_items);
    mas.reserve(num_items);
    {
        const auto d = std::max(1, optimal_power_of_two_zoom_samples_per_item - 1);
        auto item_ix = 0uz;
        auto sample_ix = first_sample_ix;
        for (; item_ix < num_items; item_ix++, sample_ix += optimal_power_of_two_zoom_samples_per_item) {
            const auto [mi, ma] = compute_min_max(sample_ix - d, sample_ix + d);
            mis.emplace_back(mi);
            mas.emplace_back(ma);
        }
    }
    simple_nav_wave_visualization_storage = SimpleNavWaveVisualizationStorage{
      .num_pixels_along_time = s->nav_wave.num_pixels_along_time.get(),
      .num_pixels_along_amp = s->nav_wave.num_pixels_along_amp.get(),
      .first_last_item_time_sec = new_time_range_sec,
      .seconds_per_item = optimal_power_of_two_zoom_seconds_per_item,
      .seconds_per_item_range =
        Interval<double>{
                         optimal_power_of_two_zoom_seconds_per_item * pow(2.0, -0.25), optimal_power_of_two_zoom_seconds_per_item * 2.0
        },
      .min_amps_px = MOVE(mis),
      .max_amps_px = MOVE(mas),
    };
    return true;
}

} // namespace

Session::Session(fs::path audio_path_arg, mediaio::AudioBuffer ab)
    : audio_path(MOVE(audio_path_arg))
    , audio_buffer(MOVE(ab))
    , nav_wave(ifcast<double>(audio_buffer.num_frames()) / ifcast<double>(audio_buffer.sample_rate))
{
    mono_audio_for_nav.register_modifier([this](vector<float>& x) {
        return mono_audio_for_nav_modifier(this, x);
    });
    simple_nav_wave_visualization_storage.register_modifier(
      [this](optional<SimpleNavWaveVisualizationStorage>& x) -> bool {
          return simple_nav_wave_visualization_storage_modifier(this, x);
      }
    );
}
