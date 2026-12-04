#include "test_fixture.h"

#include <magic_enum/magic_enum.hpp>

#define RF(...) static_cast<Recorder*>(ctx)->calls.emplace_back(format(__VA_ARGS__))

UI make_ui_for_recording(Recorder* r)
{
    return UI{
      .ctx = r,
      .quit_application =
        [](void* ctx) {
            RF("quit_application()");
        },
      .show_modal_dialog =
        [](void* ctx, ui::ModalDialog md) {
            RF("show_modal_dialog({})", magic_enum::enum_name(md));
        },
      .show_alert =
        [](void* ctx, const char* title, const char* message) {
            RF("show_alert(\"{}\",\"{}\")", title, message);
        },
      .open_welcome_window =
        [](void* ctx) {
            RF("open_welcome_window()");
        },
      .close_welcome_window =
        [](void* ctx) {
            RF("close_welcome_window()");
        },
      .open_new_session_window =
        [](void* ctx, app::SessionId sid, const char* title) {
            RF("open_new_session_window({},\"{}\")", sid, title);
        }
    };
}

SessionUI make_session_ui_for_recording(Recorder* r)
{
    return SessionUI{
      .ctx = r,
      .close =
        [](void* ctx) {
            RF("close()");
        },
      .show_modal_dialog =
        [](void* ctx, ui::ModalDialog md) {
            RF("show_modal_dialog({})", magic_enum::enum_name(md));
        },
      .show_alert =
        [](void* ctx, const char* title, const char* message) {
            RF("show_alert(\"{}\",\"{}\")", title, message);
        },
      .change_notification =
        [](void* ctx, ChangeTargetBitset change_target) {
            RF("change_notification({})", to_string(change_target));
        }
    };
}
#undef RF
