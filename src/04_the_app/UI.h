#pragma once

// The UI as seen by the App: plain C function pointers, so that a UI written in another language (e.g. Swift) can
// provide them directly. A null pointer means the UI doesn't handle that call.
//
// Parameters: no references (T&, const T&). Swift accepts them but the call crashes at runtime. Use values,
// `const T*` or std::span (see product_design/swift_cpp_interop.md, 1.1).
struct UI {
    // Passed to each function as the first argument, the App doesn't use it otherwise.
    void* ctx = nullptr;

    // Commands. Called at the end of processing a message, after the state has been updated, so they may read the
    // state.

    // Shows the dialog for choosing an audio file. On OK the UI posts appmsg::OpenAudioFile, on cancel nothing.
    void (*show_open_audio_file_dialog)(void* ctx) = nullptr;

    // Change notifications. Called when an AppState field becomes out of date, i.e. one of its inputs changed (its
    // value may be the same). Called while a message is being processed, so it must not read the state, only record
    // that the field changed. Called once, then again only after the field has been read through appstate::<field>().

    void (*audio_file_path_changed)(void* ctx) = nullptr;
};
