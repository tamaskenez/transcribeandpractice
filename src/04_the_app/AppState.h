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

struct AppState {
    ReactiveStateEngine rse;

    rse::Value<string> audio_file_path;
    rse::Computed<rse::Timestamp> audio_file_path_version;
};
#endif
