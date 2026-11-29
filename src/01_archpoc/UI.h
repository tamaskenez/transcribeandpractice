#pragma once

// The UI as seen by the App: plain C function pointers, so that a UI written in another language (e.g. Swift) can
// provide them directly. A null pointer means the UI doesn't handle that call.
struct UI {
    // Passed to each function as the first argument, the App doesn't use it otherwise.
    void* ctx;

    void (*display_alert)(void* ctx, const char* s);

    // Called by the App after a message has been processed, once for each AppState field whose value changed.
    void (*x_changed)(void* ctx);

    void (*y_changed)(void* ctx);

    void (*sum_changed)(void* ctx);
};
