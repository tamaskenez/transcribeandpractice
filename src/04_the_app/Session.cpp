#include "Session.h"

Session::Session(fs::path audio_path_arg, mediaio::AudioBuffer ab)
    : audio_path(MOVE(audio_path_arg))
    , audio_buffer(MOVE(ab))
{
}
