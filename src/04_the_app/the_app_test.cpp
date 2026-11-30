#include <gtest/gtest.h>

#include "App.h"
#include "AppConstants.h"
#include "UI.h"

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

UI recording_ui(Recorder* r)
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

using Calls = std::vector<std::string>;

// Initializes the global app with a recording UI for the duration of a test, rendered once so that all fields are
// observed.
class TheApp : public ::testing::Test
{
protected:
    Recorder ui;
    bool initialized = false;

    void SetUp() override
    {
        app::initialize(recording_ui(&ui));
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
};
} // namespace

TEST(TheAppNoFixture, initialize_and_quit)
{
    app::initialize(UI{});
    app::quit();
    // Can be initialized again after quit.
    app::initialize(UI{});
    app::quit();
}

TEST_F(TheApp, init_and_quit)
{
    EXPECT_EQ(ui.call(0), "open_welcome_window()");
    app_quit();
    EXPECT_EQ(ui.calls.size(), 1);
}

TEST_F(TheApp, close_welcome_window)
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

TEST_F(TheApp, open_missing_file)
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

// AppConstants.h is generated from src/app_constants.json; check that it compiles and has values of the right types.
TEST(TheAppNoFixture, app_constants_are_generated)
{
    static_assert(std::is_same_v<decltype(appconst::app_name), const std::string_view>);
    static_assert(std::is_same_v<decltype(appconst::build_number), const int>);
    EXPECT_FALSE(appconst::app_name.empty());
    EXPECT_FALSE(appconst::bundle_id.empty());
    EXPECT_GT(appconst::main_window_min_width, 0);
}
