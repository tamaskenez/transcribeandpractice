#include "../mediaio/mediaio.h"
#include "App.h"
#include "AppImpl.h"
#include "App_private.h"
#include "appmsg.h"
#include "mediaio.h"

namespace app
{
void handle(appmsg::FileOpenCommand)
{
    auto& a = the_app();
    a.ui.show_modal_dialog(a.ui.ctx, UI::open_audio_file);
}

void handle(const appmsg::OpenAudioFile& msg)
{
    if (msg.path.empty()) {
        assert(false);
        return;
    }
    auto& a = the_app();
    // We don't have a session at this point, create a new session with this audio file.
    // Load audio file in full, display error message on error or create new session.
    auto af = mediaio::load_audio_file(msg.path);
    if (!af) {
        af.error()
    }
}

void handle(const appmsg::OpenNewOrThisWindowResponse& msg)
{
    switch (msg.window) {
    case appmsg::OpenNewOrThisWindowResponse::Window::new_window:
        break;
    case appmsg::OpenNewOrThisWindowResponse::Window::this_window:
        break;
    }
}
} // namespace app
