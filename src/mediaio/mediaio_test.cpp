#include "mediaio.h"

#include <dr_wav.h>
#include <gtest/gtest.h>
#include <meadow/file.h>

namespace
{
fs::path test_dir()
{
    auto d = fs::path(TESTING_OUTPUT_DIR) / "mediaio_test";
    fs::create_directories(d);
    return d;
}

// Writes a 16-bit stereo WAV: left channel counts up from 0, right channel counts down from 0.
void write_test_wav(const fs::path& path, int sample_rate, int num_frames)
{
    drwav_data_format fmt{};
    fmt.container = drwav_container_riff;
    fmt.format = DR_WAVE_FORMAT_PCM;
    fmt.channels = 2;
    fmt.sampleRate = iicast<drwav_uint32>(sample_rate);
    fmt.bitsPerSample = 16;
    drwav wav;
    ASSERT_TRUE(drwav_init_file_write(&wav, path.string().c_str(), &fmt, nullptr));
    vector<int16_t> interleaved;
    for (int i = 0; i < num_frames; ++i) {
        interleaved.push_back(iicast<int16_t>(i));
        interleaved.push_back(iicast<int16_t>(-i));
    }
    EXPECT_EQ(drwav_write_pcm_frames(&wav, iicast<drwav_uint64>(num_frames), interleaved.data()), num_frames);
    drwav_uninit(&wav);
}
} // namespace

TEST(mediaio, loads_wav)
{
    const auto path = test_dir() / "stereo16.wav";
    constexpr int sample_rate = 44100;
    constexpr int num_frames = 10000;
    write_test_wav(path, sample_rate, num_frames);

    auto r = mediaio::load_audio_file(path);
    ASSERT_TRUE(r) << r.error();
    EXPECT_EQ(r->sample_rate, sample_rate);
    ASSERT_EQ(r->channels.size(), 2u);
    ASSERT_EQ(r->num_frames(), iicast<size_t>(num_frames));
    for (int i = 0; i < num_frames; ++i) {
        const auto ix = iicast<size_t>(i);
        ASSERT_EQ(r->channels[0][ix], static_cast<float>(i) / 32768.0f) << i;
        ASSERT_EQ(r->channels[1][ix], static_cast<float>(-i) / 32768.0f) << i;
    }
}

TEST(mediaio, missing_file_is_error)
{
    auto r = mediaio::load_audio_file(test_dir() / "does_not_exist.wav");
    ASSERT_FALSE(r);
    EXPECT_FALSE(r.error().empty());
}

TEST(mediaio, non_audio_file_is_error)
{
    const auto path = test_dir() / "not_audio.wav";
    ASSERT_TRUE(write_string_to_file("This is not an audio file.\n", path));
    auto r = mediaio::load_audio_file(path);
    ASSERT_FALSE(r);
    EXPECT_FALSE(r.error().empty());
}
