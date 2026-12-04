#pragma once

#include "Interval.h"
#include "SimpleNavWaveVisualizationStorage.h"

#include "app_interface/UI.h"

#include "mediaio.h"

#include <meadow/cppext.h>
#include <meadow/rse/ReactiveStateEngine.h>

enum class StereoMix {
    L, // Left channel only, or mono channel if there's only one in audio_buffer.
    R, // Right channel only.
    M, // nav/analysis: (L+R)/2, audio: stereo
    S, // (L-R)/2
};

struct Session {
    fs::path audio_path;
    mediaio::AudioBuffer audio_buffer;
    SessionUI sui;

    ReactiveStateEngine rse;

    rse::Value<StereoMix> stereo_mix = StereoMix::L;

    rse::Computed<vector<float>> mono_audio_for_nav;

    // The waveform display of the navigator window.
    struct NavWave {
        // "pixel" is whatever resolution the UI thinks we should render the waveform, can be logical or physical pixels
        // (matters only on Mac). Probably, given wave visualizations are blurry by nature, it isn't worth to use
        // physical pixels.
        rse::Value<int> num_pixels_along_time = 0;
        rse::Value<int> num_pixels_along_amp = 0;
        // When amp_gain = 1.0, sample values -1.0 .. 1.0 corresponds to the two edges of the wave display. Note that it
        // makes a finite with point or line at -1.0 or 1.0 partly out of the rectangle of the wave display.
        rse::Value<double> amp_gain = 1.0;

        // The time values corresponding to the two edges of the wave display. Note that samples imagined
        // to happen at regular time intervals as opposed to occupy the time duration between regular time
        // intervals. That is, sample at time = 0 seconds is at t = 0 seconds not between 0 < t < 1/fs.
        rse::Value<Interval<double>> time_view_sec;

        NODIS double pixels_per_second() const
        {
            return ifcast<double>(num_pixels_along_amp.get()) / time_view_sec.get().length();
        }
        NODIS double seconds_per_pixel() const
        {
            return time_view_sec.get().length() / ifcast<double>(num_pixels_along_amp.get());
        }

        explicit NavWave(double audio_buffer_duration_sec)
            : time_view_sec(Interval<double>{0.0, audio_buffer_duration_sec})
        {
            CHECK(audio_buffer_duration_sec >= 0);
        }
    } nav_wave;

    double playhead_sec = NAN;

    rse::Computed<optional<SimpleNavWaveVisualizationStorage>> simple_nav_wave_visualization_storage;

    Session(fs::path audio_path, mediaio::AudioBuffer ab);
};
