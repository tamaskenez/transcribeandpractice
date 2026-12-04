#pragma once

#include "UI.h"

#include <string>

namespace appmsg
{
// File → Open… , or an Open button on welcome screen was chosen.
struct FileOpenCommand {
};

struct UserPickedFileToOpen {
    std::string path;
};

// Sent when user clicks on Windows title bar close button or File > Close
struct CloseCommand {
};

// Sent after a session window was closed.
struct WindowClosed {
};

struct WelcomeWindowOpened {
};

struct SessionWindowOpened {
    SessionUI sui;
};

struct SetNavigatorWaveDimensions {
    // Whatever resolution the UI needs the data in (logical/physical). Probably logical is enough even on Retina.
    int num_pixels_along_time, num_pixels_along_amp;
};
} // namespace appmsg
