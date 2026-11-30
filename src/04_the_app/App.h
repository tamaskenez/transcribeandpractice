#pragma once

#include "SessionId.h"
#include "appmsg.h"

// Application interface which is used by the UI
// Operates on a global instance of the application.

struct UI;
struct SessionUI;

namespace app
{
// Must be called before any other function, and not again until quit().
// Later, start options, like command line arguments can be added here.
void initialize(const UI& ui);

void set_session_ui(SessionId sid, const SessionUI& msg); // Sent after the UI was asked to open a new session window.
void quit();

// When sid == 0 it's from the welcome window, otherwise, from session window.
void handle(appmsg::WelcomeWindowOpened);
void handle(SessionId sid, const appmsg::SessionWindowOpened&);
void handle(SessionId sid, appmsg::WindowClosed);    // Might be from welcome window
void handle(SessionId sid, appmsg::FileOpenCommand); // Might be from welcome window
void handle(SessionId sid, appmsg::CloseCommand);    // Might be from welcome window

void handle(SessionId sid, const appmsg::UserPickedFileToOpen&); // Might be from welcome window
} // namespace app
