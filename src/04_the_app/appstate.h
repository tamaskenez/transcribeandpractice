#pragma once

#include "SessionId.h"

#include <cmath>
#include <optional>
#include <string>

// UI-facing reads of the application state. These are the only way the UI sees the state.

// Suggested pattern for state that is updated and the UI needs to be notified:
// - for each rse:: variable (value or computed) create a corresponding `rse::Computed<rse::Timestamp>
//   varname_ui_version` variable and set up with `register_version(varname)`. This variable will
//   store the last version of `varname` which the UI has already seen.
// - the getter (declared here) will update the varname_ui_version variable and return the actual value
// - the UI can be notified from an out-of-date-observer attached to varname_ui_version
//   (register_out_of_date_observer)

namespace appstate
{
struct AudioFileData {
    std::string filename;
    int sample_rate = 0;
    double length_sec = NAN;
};
std::optional<AudioFileData> get_audio_file_data(app::SessionId sid);
} // namespace appstate

// The state itself is built from meadow's reactive nodes, which Swift doesn't import.
#if !defined(__swift__)
  #if 0
    #include "Session.h"

    #include <meadow/cppext.h>
    #include <meadow/rse/ReactiveStateEngine.h>

struct SavedSession {}; // TODO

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

namespace UIFlow
{
}

struct AppState {
    ReactiveStateEngine rse;

    unique_ptr<Session> sessions;
};

  #endif

#endif
