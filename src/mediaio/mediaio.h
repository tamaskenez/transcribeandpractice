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

struct FormatDescription {
    string name;               // The FFmpeg demuxer's AVInputFormat::long_name, e.g. "WAV / WAVE (Waveform Audio)".
    vector<string> extensions; // File extensions we open with it, with the dot, e.g. ".wav".
};

// The file formats load_audio_file() reads: one entry per demuxer of our FFmpeg build (see conanfile.txt), the same on
// every platform. A fixed list, nothing is computed at runtime; unit tests check it against FFmpeg.
// The extensions are ours, not AVInputFormat::extensions: FFmpeg's lists are missing for many demuxers (e.g. WAV) and
// include video/image extensions for others (e.g. .heic for QuickTime / MOV). No extension appears twice.
NODIS const vector<FormatDescription>& get_supported_audio_read_formats();

} // namespace mediaio
