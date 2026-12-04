#include "app_interface/App.h"
#include "app_interface/appmsg.h"

#include "AppImpl.h"
#include "mediaio.h"
#include "utility.h"

namespace app
{

void handle(appmsg::WelcomeWindowOpened)
{
    assert(!APP.welcome_window_open);
    APP.welcome_window_open = true;
}

void handle(SessionId sid, const appmsg::SessionWindowOpened& msg)
{
    auto it = APP.sessions.find(sid);
    if (it == APP.sessions.end()) {
        assert(false);
        return;
    }
    it->second.sui = msg.sui;
}

void handle(SessionId sid, appmsg::WindowClosed)
{
    if (sid) {
        auto it = APP.sessions.find(sid);
        if (it != APP.sessions.end()) {
            APP.sessions.erase(it);
        } else {
            assert(false);
            return;
        }
    } else {
        assert(APP.welcome_window_open);
        APP.welcome_window_open = false;
    }
    if (!APP.welcome_window_open && APP.sessions.empty()) {
        APP.ui.quit_application(APP.ui.ctx);
    }
}

void handle(SessionId sid, appmsg::FileOpenCommand)
{
    if (sid) {
        if (auto* sui = APP.get_sui(sid)) {
            sui->show_modal_dialog(sui->ctx, ui::ModalDialog::open_audio_file);
        }
    } else {
        APP.ui.show_modal_dialog(APP.ui.ctx, ui::ModalDialog::open_audio_file);
    }
}

void handle(SessionId sid, appmsg::CloseCommand)
{
    if (sid) {
        if (auto* sui = APP.get_sui(sid)) {
            // TODO: this is where modified sessions needs to be saved/deleted or close canceled
            sui->close(sui->ctx);
        }
    } else {
        // Note that this message is not necessary, the UI can close the welcome window
        auto& ui = APP.ui;
        ui.close_welcome_window(ui.ctx);
    }
}

void handle(SessionId sid, const appmsg::UserPickedFileToOpen& msg)
{
    assert(sid != app::k_welcome_window_session_id || APP.welcome_window_open);
    if (msg.path.empty()) {
        assert(false);
        return;
    }

    const auto audio_file_path = path_from_string(msg.path);
    auto ab = mediaio::load_audio_file(audio_file_path);
    if (!ab) {
        const auto title = format("Failed to open {}", quoted_filename(audio_file_path));
        const auto message = format("Reason: {}, full path: {}", ab.error(), quoted_path(audio_file_path));
        if (sid) {
            // Invoked from session window.
            if (auto* sui = APP.get_sui(sid)) {
                sui->show_alert(sui->ctx, title.c_str(), message.c_str());
            }
        } else {
            // Invoked from welcome window.
            APP.ui.show_alert(APP.ui.ctx, title.c_str(), message.c_str());
        }
        return;
    }

    // Close welcome window
    auto& ui = APP.ui;
    if (!sid) {
        ui.close_welcome_window(ui.ctx);
    }
    // Open new session
    const auto new_sid = APP.next_session_id++;
    const auto itb = APP.sessions.try_emplace(new_sid, audio_file_path, MOVE(*ab));
    assert(itb.second);
    ui.open_new_session_window(ui.ctx, new_sid, msg.path.c_str());
}

void handle(SessionId sid, const appmsg::SetNavigatorWaveDimensions& msg)
{
    if (auto* s = APP.get_session(sid)) {
        s->nav_wave.num_pixels_along_time.set(msg.num_pixels_along_time);
        s->nav_wave.num_pixels_along_amp.set(msg.num_pixels_along_amp);
        s->sui.change_notification(s->sui.ctx, ChangeTargetBitset::change_target_nav_wave);
    } else {
        assert(false);
    }
}

} // namespace app
