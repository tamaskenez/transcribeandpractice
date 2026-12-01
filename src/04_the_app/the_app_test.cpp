#include <gtest/gtest.h>

#include "App.h"
#include "AppConstants.h"
#include "UI.h"
#include "appstate.h"
#include "utility.h"

#include <magic_enum/magic_enum.hpp>
#include <meadow/cppext.h>

#include <string>
#include <vector>

namespace
{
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

UI make_ui_for_recording(Recorder* r)
{
#define RF(...) static_cast<Recorder*>(ctx)->calls.emplace_back(format(__VA_ARGS__))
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
#undef RF
}

SessionUI make_session_ui_for_recording(Recorder* r)
{
#define RF(...) static_cast<Recorder*>(ctx)->calls.emplace_back(format(__VA_ARGS__))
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
        }
    };
#undef RF
}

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
} // namespace

TEST(TheApp, initialize_and_quit)
{
    app::initialize(UI{});
    app::quit();
    // Can be initialized again after quit.
    app::initialize(UI{});
    app::quit();
}

TEST_F(TheAppF, init_and_quit)
{
    EXPECT_EQ(ui.call(0), "open_welcome_window()");
    app_quit();
    EXPECT_EQ(ui.calls.size(), 1);
}

TEST_F(TheAppF, close_welcome_window)
{
    EXPECT_EQ(ui.next_call(), "open_welcome_window()");
    app::handle(appmsg::WelcomeWindowOpened{});
    EXPECT_TRUE(ui.all_calls_read());
    app::handle(0, appmsg::CloseCommand{});
    EXPECT_EQ(ui.next_call(), "close_welcome_window()");
    app::handle(0, appmsg::WindowClosed{});
    EXPECT_EQ(ui.next_call(), "quit_application()");
    EXPECT_TRUE(ui.all_calls_read());
}

TEST_F(TheAppF, open_missing_file)
{
    app::handle(appmsg::WelcomeWindowOpened{});
    ui.read_all();
    app::handle(0, appmsg::FileOpenCommand{});
    EXPECT_EQ(ui.next_call(), "show_modal_dialog(open_audio_file)");
    const auto no_such_file = "no such file 123";
    app::handle(0, appmsg::UserPickedFileToOpen{.path = no_such_file});
    auto nc = ui.next_call();
    EXPECT_TRUE(nc.starts_with("show_alert("));
    EXPECT_TRUE(nc.contains(no_such_file));
}

enum class OpenValidFileAnd {
    close_session,
    open_another_valid_file,
    open_invalid_file
};

class TheAppF_OpenValidFileAnd
    : public TheAppF
    , public testing::WithParamInterface<OpenValidFileAnd>
{
};

TEST_P(TheAppF_OpenValidFileAnd, open_valid_file_and)
{
    app::handle(appmsg::WelcomeWindowOpened{});
    ui.read_all();
    app::handle(0, appmsg::FileOpenCommand{});
    EXPECT_EQ(ui.next_call(), "show_modal_dialog(open_audio_file)");
    constexpr auto k_filename = "small_audio_file.mp3";
    constexpr int k_sample_rate = 48000;
    constexpr auto k_length_sec = 1.384625;
    const auto valid_file = copy_to_string(path_from_string(TEST_DATA_DIR) / k_filename);
    const auto sid = app::k_first_session_id;
    auto afd = appstate::get_audio_file_data(sid);
    EXPECT_FALSE(afd);
    app::handle(0, appmsg::UserPickedFileToOpen{.path = valid_file});
    EXPECT_EQ(ui.next_call(), "close_welcome_window()");
    app::handle(app::k_welcome_window_session_id, appmsg::WindowClosed{});
    EXPECT_EQ(ui.next_call(), format("open_new_session_window({},\"{}\")", sid, valid_file));
    app::handle(sid, appmsg::SessionWindowOpened{.sui = new_session_ui(sid)});
    afd = appstate::get_audio_file_data(sid);
    EXPECT_TRUE(afd);
    EXPECT_EQ(afd->filename, k_filename);
    EXPECT_EQ(afd->sample_rate, k_sample_rate);
    EXPECT_NEAR(afd->length_sec, k_length_sec, 0.000001);
    switch (GetParam()) {
    case OpenValidFileAnd::close_session:
        app::handle(sid, appmsg::CloseCommand{});
        EXPECT_TRUE(ui.all_calls_read());
        EXPECT_EQ(sessions.at(sid).next_call(), "close()");
        EXPECT_TRUE(sessions.at(sid).all_calls_read());
        app::handle(sid, appmsg::WindowClosed{});
        EXPECT_EQ(ui.next_call(), "quit_application()");
        EXPECT_TRUE(ui.all_calls_read());
        EXPECT_TRUE(sessions.at(sid).all_calls_read());
        break;
    case OpenValidFileAnd::open_another_valid_file: {
        constexpr auto k_filename2 = "another_small_audio_file.flac";
        constexpr int k_sample_rate2 = 32000;
        constexpr auto k_length_sec2 = 3.674906;
        const auto valid_file2 = copy_to_string(path_from_string(TEST_DATA_DIR) / k_filename2);
        app::handle(sid, appmsg::UserPickedFileToOpen{.path = valid_file2});
        const auto sid2 = sid + 1;
        EXPECT_EQ(ui.next_call(), format("open_new_session_window({},\"{}\")", sid2, valid_file2));
        app::handle(sid2, appmsg::SessionWindowOpened{.sui = new_session_ui(sid2)});
        afd = appstate::get_audio_file_data(sid2);
        EXPECT_TRUE(afd);
        EXPECT_EQ(afd->filename, k_filename2);
        EXPECT_EQ(afd->sample_rate, k_sample_rate2);
        EXPECT_NEAR(afd->length_sec, k_length_sec2, 0.000001);
        EXPECT_TRUE(ui.all_calls_read());
        EXPECT_TRUE(sessions.at(sid).all_calls_read());
    } break;
    case OpenValidFileAnd::open_invalid_file:
        app::handle(sid, appmsg::UserPickedFileToOpen{.path = "no such file"});
        EXPECT_TRUE(sessions.at(sid).next_call().starts_with("show_alert("));
        EXPECT_TRUE(ui.all_calls_read());
        EXPECT_TRUE(sessions.at(sid).all_calls_read());
        break;
    }
}

constexpr auto k_open_valid_file_and_enum_values = magic_enum::enum_values<OpenValidFileAnd>();
INSTANTIATE_TEST_SUITE_P(
  open_valid_file_and_suite, TheAppF_OpenValidFileAnd, testing::ValuesIn(k_open_valid_file_and_enum_values)
);

// AppConstants.h is generated from src/app_constants.json; check that it compiles and has values of the right types.
TEST(TheApp, app_constants_are_generated)
{
    static_assert(std::is_same_v<decltype(appconst::app_name), const std::string_view>);
    static_assert(std::is_same_v<decltype(appconst::build_number), const int>);
    EXPECT_FALSE(appconst::app_name.empty());
    EXPECT_FALSE(appconst::bundle_id.empty());
    EXPECT_GT(appconst::main_window_min_width, 0);
}
