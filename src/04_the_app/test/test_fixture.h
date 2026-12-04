#pragma once

#include "app_interface/App.h"
#include "app_interface/UI.h"

#include <gtest/gtest.h>
#include <meadow/cppext.h>

// Records the UI calls. Passed to the UI functions as `ctx`.
struct Recorder {
    std::vector<std::string> calls;
    size_t next_call_to_read = 0;

    NODIS string call(size_t i) const
    {
        if (i < calls.size()) {
            return calls[i];
        }
        return format("ERROR: invoked calls({}) but there are only {} calls", i, calls.size());
    }
    NODIS string next_call()
    {
        if (next_call_to_read < calls.size()) {
            return calls[next_call_to_read++];
        }
        return format("ERROR: no more calls, there are only {} calls", calls.size());
    }
    NODIS bool all_calls_read() const
    {
        return next_call_to_read == calls.size();
    }
    void read_all()
    {
        next_call_to_read = calls.size();
    }
};

UI make_ui_for_recording(Recorder* r);

SessionUI make_session_ui_for_recording(Recorder* r);

using Calls = std::vector<std::string>;

// Initializes the global app with a recording UI for the duration of a test, rendered once so that all fields are
// observed.
class TheAppF : public ::testing::Test
{
protected:
    Recorder ui;
    unordered_map<app::SessionId, Recorder> sessions;

    bool initialized = false;

    void SetUp() override
    {
        app::initialize(make_ui_for_recording(&ui));
        initialized = true;
    }

    void app_quit()
    {
        app::quit();
        initialized = false;
    }

    void TearDown() override
    {
        if (initialized) {
            app::quit();
        }
    }

    SessionUI new_session_ui(app::SessionId sid)
    {
        CHECK(!sessions.contains(sid));
        return make_session_ui_for_recording(&sessions[sid]);
    }
};
