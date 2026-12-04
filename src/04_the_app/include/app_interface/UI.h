#pragma once

#include "ChangeTargetBitset.h"
#include "SessionId.h"

// The UI as seen by the App: plain C function pointers, so that a UI written in another language (e.g. Swift) can
// provide them directly. Each one defaults to a function that does nothing, so a UI only sets the ones it handles.
// Never set one to null, the App calls them without checking.
//
// Parameters: no references (T&, const T&). Swift accepts them but the call crashes at runtime. Use values,
// `const T*` or std::span (see product_design/swift_cpp_interop.md, 1.1).

// C++ -> UI function to control state/actions not specific to an existing session window

namespace ui
{
enum class ModalDialog {
    // Shows the dialog for choosing an audio file. On OK the UI posts appmsg::UserPickedFileToOpen., on cancel nothing.
    open_audio_file
};
} // namespace ui

struct UI {
    // Passed to each function as the first argument, the App doesn't use it otherwise.
    void* ctx{};

    // Commands. Called at the end of processing a message, after the state has been updated, so they may read the
    // state.

    // Makes the UI (which also acts as application shell) to quit the application. No messages are expected after this.
    void (*quit_application)(void* ctx) = [](void*) {};

    // Show specified modal dialog over the welcome screen.
    void (*show_modal_dialog)(void* ctx, ui::ModalDialog md) = [](void*, ui::ModalDialog) {};

    // Shows an alert with a title, a message and an OK button. title and message are only valid during the call.
    void (*show_alert)(void* ctx, const char* title, const char* message) = [](void*, const char*, const char*) {};

    void (*open_welcome_window)(void* ctx) = [](void*) {};
    void (*close_welcome_window)(void* ctx) = [](void*) {};

    void (*open_new_session_window)(void* ctx, app::SessionId sid, const char* title) =
      [](void*, app::SessionId, const char*) {};
};

// C++ -> UI API to control a specific session window
struct SessionUI {
    void* ctx{};

    // Close this session window. Notify when it's closed.
    void (*close)(void* ctx) = [](void*) {};

    // Show specified modal dialog over the session window.
    void (*show_modal_dialog)(void* ctx, ui::ModalDialog md) = [](void*, ui::ModalDialog) {};

    // Shows an alert with a title, a message and an OK button. title and message are only valid during the call.
    void (*show_alert)(void* ctx, const char* title, const char* message) = [](void*, const char*, const char*) {};

    void (*change_notification)(void* ctx, ChangeTargetBitset change_target) = [](void*, ChangeTargetBitset) {};
};
