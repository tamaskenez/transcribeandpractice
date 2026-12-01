#pragma once

#include "Session.h"
#include "UI.h"

#include <meadow/cppext.h>

// The internal application implementation and access to the global application from within this App
// component.

struct AppImpl;

// The global app, which must have been initialized.
AppImpl& the_app();

struct AppImpl {
    using SessionId = app::SessionId;
    UI ui{};
    unordered_map<SessionId, Session> sessions;
    SessionId next_session_id = app::k_first_session_id;
    bool welcome_window_open = false;

    SessionUI* get_sui(SessionId id);
};

// The global app, which must have been initialized.
AppImpl& the_app();

#define APP the_app()
