#pragma once

// The UI as seen by the App: plain C function pointers, so that a UI written in another language (e.g. Swift) can
// provide them directly. A null pointer means the UI doesn't handle that call.
struct UI {
    // Passed to each function as the first argument, the App doesn't use it otherwise.
    void* ctx = nullptr;

    // Called at the end of processing a message, after the state has been updated, so it may read the state.
    void (*display_alert)(void* ctx, const char* s) = nullptr;

    // Called when an AppState field becomes out of date, i.e. one of its inputs changed (its value may be the same).
    // Called while a message is being processed, so it must not read the state, only record that the field changed.
    // Called once, then again only after the field has been read through appstate::x() etc.
    void (*x_changed)(void* ctx) = nullptr;

    void (*y_changed)(void* ctx) = nullptr;

    void (*sum_changed)(void* ctx) = nullptr;
};
