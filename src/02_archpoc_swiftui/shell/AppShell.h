#pragma once

// The C++ part of the AppShell of the SwiftUI frontend: creates the global App and connects it to a UI implemented
// in Swift. Swift can't subclass the C++ `UI` interface, so the UI is passed in as a table of C function pointers.
// This header (and what it includes) is the C++ API visible from Swift, see module.modulemap.

#include "App.h"
#include "AppState.h"

struct UICallbacks {
    void (*display_alert)(const char* s);
    void (*x_changed)();
    void (*y_changed)();
    void (*sum_changed)();
};

// Initializes the global App (see App.h) and connects it to the UI. Must be called once, before any other call.
void start_app_shell(UICallbacks callbacks);

// Destroys the global App.
void stop_app_shell();
