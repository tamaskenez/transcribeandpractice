#include "appstate.h"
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
} // namespace appstate
