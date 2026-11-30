#pragma once

#include <string>

namespace appmsg
{
// File → Open… was chosen: the App asks the UI to show the open dialog.
struct FileOpenCommand {
};

// The user picked/dragged an audio file in the open dialog. UTF-8 path.
struct OpenAudioFile {
    std::string path;
};

} // namespace appmsg
