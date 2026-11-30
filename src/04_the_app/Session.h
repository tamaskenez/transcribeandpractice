#pragma once

#include "UI.h"

#include <meadow/cppext.h>

#include "mediaio.h"

struct Session {
    fs::path audio_path;
    mediaio::AudioBuffer audio_buffer;
    SessionUI sui;

    Session(fs::path audio_path, mediaio::AudioBuffer ab);
};
