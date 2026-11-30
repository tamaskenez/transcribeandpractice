#pragma once

// UI-facing reads of the AppState fields, implemented in App.cpp. These are the only way the Swift UI sees the state.
// Each read also re-arms the field's out-of-date observer, so the next change triggers the matching UI callback
// (audio_file_path_changed, ...) again.
namespace appstate
{
// UTF-8 path of the chosen audio file, empty if none. Valid until the next message is processed.
const char* audio_file_path();
} // namespace appstate

// The state itself is built from meadow's reactive nodes, which Swift doesn't import.
#if !defined(__swift__)
  #include <meadow/rse/ReactiveStateEngine.h>

struct SavedSession {
}; // TODO
struct RecentProject {
    fs::path audio_file_path;
    optional<fs::path> project_path;
    string session_id;
    chr::system_clock::time_point last_opened_time;
};

class Persistent
{
public:
    vector<RecentProject> get_recent_projects() const
    {
        return {};
    } // TODO
    unique_ptr<SavedSession> get_saved_session(UNUSED string session_id) const
    {
        return nullptr;
    } // TODO
};

struct Session {
};

namespace UIFlow
{
}

struct AppState {
    ReactiveStateEngine rse;

    unique_ptr<Session> session;
};
#endif
