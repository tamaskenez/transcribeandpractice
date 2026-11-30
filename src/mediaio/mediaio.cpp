#include "mediaio.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/error.h>
#include <libswresample/swresample.h>
}

namespace mediaio
{
namespace
{
struct FormatContextDeleter {
    void operator()(AVFormatContext* p) const
    {
        avformat_close_input(&p);
    }
};
struct CodecContextDeleter {
    void operator()(AVCodecContext* p) const
    {
        avcodec_free_context(&p);
    }
};
struct PacketDeleter {
    void operator()(AVPacket* p) const
    {
        av_packet_free(&p);
    }
};
struct FrameDeleter {
    void operator()(AVFrame* p) const
    {
        av_frame_free(&p);
    }
};
struct SwrContextDeleter {
    void operator()(SwrContext* p) const
    {
        swr_free(&p);
    }
};

string av_error_string(int errnum)
{
    array<char, AV_ERROR_MAX_STRING_SIZE> buf{};
    if (av_strerror(errnum, buf.data(), buf.size()) < 0) {
        return format("unknown FFmpeg error {}", errnum);
    }
    return string(buf.data());
}

unexpected<string> av_failure(string_view what, int errnum)
{
    return unexpected(format("{}: {}", what, av_error_string(errnum)));
}

// Converts decoded frames (any sample format, planar or interleaved) to float planar, appending to the buffer. Created
// from the first frame, since the decoder's output format is only reliably known then.
class Converter
{
public:
    NODIS expected<void, string> append(const AVFrame& frame, AudioBuffer& out)
    {
        if (!swr) {
            if (auto r = init(frame, out); !r) {
                return r;
            }
        } else if (frame.format != in_format || frame.sample_rate != out.sample_rate
                   || av_channel_layout_compare(&frame.ch_layout, &in_layout.layout) != 0) {
            return unexpected("Audio format changes mid-stream, which is not supported.");
        }

        const int capacity = swr_get_out_samples(swr.get(), frame.nb_samples);
        if (capacity < 0) {
            return av_failure("Failed to convert samples", capacity);
        }
        vector<uint8_t*> planes(out.channels.size());
        for (size_t c = 0; c < out.channels.size(); ++c) {
            auto& ch = out.channels[c];
            ch.resize(ch.size() + iicast<size_t>(capacity));
            planes[c] = reinterpret_cast<uint8_t*>(ch.data() + ch.size() - iicast<size_t>(capacity));
        }
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-const-cast): swr_convert's input type is not const-correct.
        const auto** in = const_cast<const uint8_t**>(frame.extended_data);
        const int n = swr_convert(swr.get(), planes.data(), capacity, in, frame.nb_samples);
        for (auto& ch : out.channels) {
            ch.resize(ch.size() - iicast<size_t>(capacity) + iicast<size_t>(std::max(n, 0)));
        }
        if (n < 0) {
            return av_failure("Failed to convert samples", n);
        }
        return {};
    }

private:
    // Owns the AVChannelLayout's possible heap allocation (custom channel orders).
    struct Layout {
        AVChannelLayout layout{};
        Layout() = default;
        Layout(const Layout&) = delete;
        Layout& operator=(const Layout&) = delete;
        ~Layout()
        {
            av_channel_layout_uninit(&layout);
        }
    };

    unique_ptr<SwrContext, SwrContextDeleter> swr;
    int in_format = AV_SAMPLE_FMT_NONE;
    Layout in_layout;

    NODIS expected<void, string> init(const AVFrame& frame, AudioBuffer& out)
    {
        if (frame.sample_rate <= 0) {
            return unexpected("The audio stream has no valid sample rate.");
        }
        if (frame.ch_layout.nb_channels <= 0) {
            return unexpected("The audio stream has no channels.");
        }
        if (const int r = av_channel_layout_copy(&in_layout.layout, &frame.ch_layout); r < 0) {
            return av_failure("Failed to copy channel layout", r);
        }
        in_format = frame.format;

        // Same layout and rate on both sides: swresample only converts the sample format.
        SwrContext* raw = nullptr;
        if (const int r = swr_alloc_set_opts2(
              &raw,
              &frame.ch_layout,
              AV_SAMPLE_FMT_FLTP,
              frame.sample_rate,
              &frame.ch_layout,
              static_cast<AVSampleFormat>(frame.format),
              frame.sample_rate,
              0,
              nullptr
            );
            r < 0) {
            return av_failure("Failed to create sample converter", r);
        }
        swr.reset(raw);
        if (const int r = swr_init(swr.get()); r < 0) {
            return av_failure("Failed to initialize sample converter", r);
        }

        out.sample_rate = frame.sample_rate;
        out.channels.resize(iicast<size_t>(frame.ch_layout.nb_channels));
        return {};
    }
};

// Receives all frames currently available from the decoder. Returns false at the decoder's end of stream.
NODIS expected<bool, string> receive_frames(AVCodecContext& codec, AVFrame& frame, Converter& conv, AudioBuffer& out)
{
    for (;;) {
        const int r = avcodec_receive_frame(&codec, &frame);
        if (r == AVERROR(EAGAIN)) {
            return true;
        }
        if (r == AVERROR_EOF) {
            return false;
        }
        if (r < 0) {
            return av_failure("Failed to decode audio", r);
        }
        auto appended = conv.append(frame, out);
        av_frame_unref(&frame);
        if (!appended) {
            return unexpected(std::move(appended.error()));
        }
    }
}
} // namespace

expected<AudioBuffer, string> load_audio_file(const fs::path& path)
{
    // FFmpeg expects UTF-8 paths on every platform.
    const auto u8 = path.u8string();
    const string utf8_path(u8.begin(), u8.end());

    unique_ptr<AVFormatContext, FormatContextDeleter> fmt;
    {
        AVFormatContext* raw = nullptr;
        // On failure avformat_open_input frees the context itself.
        if (const int r = avformat_open_input(&raw, utf8_path.c_str(), nullptr, nullptr); r < 0) {
            return av_failure(format("Failed to open {}", utf8_path), r);
        }
        fmt.reset(raw);
    }
    if (const int r = avformat_find_stream_info(fmt.get(), nullptr); r < 0) {
        return av_failure("Failed to read stream info", r);
    }

    const AVCodec* decoder = nullptr;
    const int stream_index = av_find_best_stream(fmt.get(), AVMEDIA_TYPE_AUDIO, -1, -1, &decoder, 0);
    if (stream_index == AVERROR_STREAM_NOT_FOUND) {
        return unexpected("The file contains no audio stream.");
    }
    if (stream_index == AVERROR_DECODER_NOT_FOUND) {
        return unexpected("The file's audio format is not supported.");
    }
    if (stream_index < 0) {
        return av_failure("Failed to find audio stream", stream_index);
    }
    const AVStream& stream = *fmt->streams[stream_index];

    unique_ptr<AVCodecContext, CodecContextDeleter> codec(avcodec_alloc_context3(decoder));
    if (!codec) {
        return unexpected("Failed to allocate decoder.");
    }
    if (const int r = avcodec_parameters_to_context(codec.get(), stream.codecpar); r < 0) {
        return av_failure("Failed to configure decoder", r);
    }
    codec->pkt_timebase = stream.time_base;
    if (const int r = avcodec_open2(codec.get(), decoder, nullptr); r < 0) {
        return av_failure("Failed to open decoder", r);
    }

    // Discard the other streams (e.g. cover art) at the demuxer.
    for (unsigned i = 0; i < fmt->nb_streams; ++i) {
        if (iicast<int>(i) != stream_index) {
            fmt->streams[i]->discard = AVDISCARD_ALL;
        }
    }

    unique_ptr<AVPacket, PacketDeleter> packet(av_packet_alloc());
    unique_ptr<AVFrame, FrameDeleter> frame(av_frame_alloc());
    if (!packet || !frame) {
        return unexpected("Out of memory.");
    }

    AudioBuffer out;
    Converter conv;
    for (;;) {
        const int r = av_read_frame(fmt.get(), packet.get());
        if (r == AVERROR_EOF) {
            break;
        }
        if (r < 0) {
            return av_failure("Failed to read audio data", r);
        }
        if (packet->stream_index != stream_index) {
            av_packet_unref(packet.get());
            continue;
        }
        const int sr = avcodec_send_packet(codec.get(), packet.get());
        av_packet_unref(packet.get());
        if (sr < 0) {
            return av_failure("Failed to decode audio", sr);
        }
        if (auto rr = receive_frames(*codec, *frame, conv, out); !rr) {
            return unexpected(std::move(rr.error()));
        }
    }

    // Drain the decoder.
    if (const int r = avcodec_send_packet(codec.get(), nullptr); r < 0) {
        return av_failure("Failed to flush decoder", r);
    }
    if (auto rr = receive_frames(*codec, *frame, conv, out); !rr) {
        return unexpected(std::move(rr.error()));
    }

    if (out.num_frames() == 0) {
        return unexpected("The audio stream contains no samples.");
    }
    return out;
}

const vector<FormatDescription>& get_supported_audio_read_formats()
{
    // Names are the demuxers' AVInputFormat::long_name strings, verbatim. The codecs each one may contain are listed in
    // conanfile.txt; a file with a codec we don't decode is still rejected by load_audio_file().
    static const vector<FormatDescription> formats{
      {"WAV / WAVE (Waveform Audio)",              {".wav", ".bwf"}                                         },
      {"Audio IFF",                                {".aiff", ".aif", ".aifc"}                               },
      {"raw FLAC",                                 {".flac"}                                                },
      {"Ogg",                                      {".ogg", ".oga", ".opus"}                                },
      {"MP2/3 (MPEG audio layer 2/3)",             {".mp3", ".mp2", ".mp1", ".m1a", ".m2a", ".mpa", ".mpeg"}},
      {"raw ADTS AAC (Advanced Audio Coding)",     {".aac", ".adts"}                                        },
      {"QuickTime / MOV",
       {".m4a", ".m4b", ".m4r", ".mp4", ".mpg4", ".mov", ".qt", ".3gp", ".3gpp", ".3g2", ".3gp2", ".xhe"}   },
      {"Apple CAF (Core Audio Format)",            {".caf", ".caff"}                                        },
      {"Sony Wave64",                              {".w64"}                                                 },
      {"LOAS AudioSyncStream",                     {".loas", ".latm"}                                       },
      {"raw AC-3",                                 {".ac3"}                                                 },
      {"raw E-AC-3",                               {".eac3", ".ec3"}                                        },
      {"3GPP AMR",                                 {".amr", ".awb"}                                         },
      {"Sun AU",                                   {".au", ".snd"}                                          },
      {"ASF (Advanced / Active Streaming Format)", {".wma", ".asf", ".wm", ".wmv"}                          },
    };
    return formats;
}
} // namespace mediaio
