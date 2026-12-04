#pragma once

#include "SessionId.h"
#include "SimpleNavWaveVisualization.h"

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

// Return visualization for the current nav wave range (possibly a bit more, before and after it, too).
SimpleNavWaveVisualization get_simple_nav_wave_visualization(app::SessionId sid);
} // namespace appstate
