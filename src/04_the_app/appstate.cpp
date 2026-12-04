#include "app_interface/appstate.h"
#include "AppImpl.h"
#include "utility.h"

namespace appstate
{
std::optional<AudioFileData> get_audio_file_data(app::SessionId sid)
{
    const auto it = APP.sessions.find(sid);
    if (it == APP.sessions.end()) {
        return nullopt;
    }
    const auto& s = it->second;
    return AudioFileData{
      .filename = copy_to_string(s.audio_path.filename()),
      .sample_rate = s.audio_buffer.sample_rate,
      .length_sec = ifcast<double>(s.audio_buffer.num_frames()) / ifcast<double>(s.audio_buffer.sample_rate),
    };
}

SimpleNavWaveVisualization get_simple_nav_wave_visualization(app::SessionId sid)
{
    auto* s = APP.get_session(sid);
    if (!s) {
        assert(false);
        return {};
    }
    const auto& storage = s->simple_nav_wave_visualization_storage.get();
    if (storage) {
        return storage->make_SimpleNavWaveVisualization();
    }
    return {};
}
} // namespace appstate
