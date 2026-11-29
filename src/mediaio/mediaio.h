#pragma once

#include <meadow/cppext.h>

namespace mediaio
{
// Decoded audio: 32-bit float, non-interleaved, all channels at the file's sample rate.
struct AudioBuffer {
    int sample_rate = 0;
    // channels[c][i]: sample i of channel c. All channels have the same length.
    vector<vector<float>> channels;

    NODIS size_t num_channels() const
    {
        return channels.size();
    }
    NODIS size_t num_frames() const
    {
        return channels.empty() ? 0 : channels.front().size();
    }
};

// Decodes the first (best) audio stream of the file with FFmpeg. Returns a human-readable reason on failure (missing
// file, unsupported format, no audio stream, decoding error).
NODIS expected<AudioBuffer, string> load_audio_file(const fs::path& path);
} // namespace mediaio
