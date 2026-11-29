#include <gtest/gtest.h>

#include "App.h"
#include "AppConstants.h"
#include "AppState.h"
#include "UI.h"

#include <string>
#include <vector>

namespace
{
// Records the UI calls. Passed to the UI functions as `ctx`.
struct Recorder {
    std::vector<std::string> calls;
};

Recorder& recorder(void* ctx)
{
    return *static_cast<Recorder*>(ctx);
}

UI recording_ui(Recorder* r)
{
    return UI{
      .ctx = r,
      .show_open_audio_file_dialog =
        [](void* ctx) {
            recorder(ctx).calls.emplace_back("show_open_audio_file_dialog");
        },
      .audio_file_path_changed =
        [](void* ctx) {
            recorder(ctx).calls.emplace_back("audio_file_path_changed");
        },
    };
}

using Calls = std::vector<std::string>;

// Reads every field, like a UI that displays all of them. This re-arms the out-of-date observers.
void render()
{
    std::ignore = appstate::audio_file_path();
}

// Initializes the global app with a recording UI for the duration of a test, rendered once so that all fields are
// observed.
class TheApp : public ::testing::Test
{
protected:
    Recorder ui;

    void SetUp() override
    {
        app::initialize();
        app::set_ui(recording_ui(&ui));
        render();
    }

    void TearDown() override
    {
        app::quit();
    }
};
} // namespace

TEST(TheAppNoFixture, initialize_and_quit)
{
    app::initialize();
    EXPECT_STREQ(appstate::audio_file_path(), "");
    app::quit();
    // Can be initialized again after quit.
    app::initialize();
    app::quit();
}

TEST(TheAppNoFixture, works_without_ui)
{
    app::initialize();
    app::handle(appmsg::FileOpenCommand{});
    app::handle(appmsg::OpenAudioFile{.path = "/a.wav"});
    EXPECT_STREQ(appstate::audio_file_path(), "/a.wav");
    app::quit();
}

TEST(TheAppDeathTest, second_initialize_is_rejected)
{
    app::initialize();
    EXPECT_DEATH(app::initialize(), "");
    app::quit();
}

TEST_F(TheApp, file_open_command_shows_dialog)
{
    app::handle(appmsg::FileOpenCommand{});
    EXPECT_EQ(ui.calls, (Calls{"show_open_audio_file_dialog"}));
    EXPECT_STREQ(appstate::audio_file_path(), "");
}

TEST_F(TheApp, open_audio_file_sets_path_and_notifies)
{
    app::handle(appmsg::OpenAudioFile{.path = "/music/ünïcode.flac"});
    EXPECT_EQ(ui.calls, (Calls{"audio_file_path_changed"}));
    EXPECT_STREQ(appstate::audio_file_path(), "/music/ünïcode.flac");
}

TEST_F(TheApp, opening_another_file_replaces_path)
{
    app::handle(appmsg::OpenAudioFile{.path = "/a.wav"});
    render();
    ui.calls.clear();
    app::handle(appmsg::OpenAudioFile{.path = "/b.wav"});
    EXPECT_EQ(ui.calls, (Calls{"audio_file_path_changed"}));
    EXPECT_STREQ(appstate::audio_file_path(), "/b.wav");
}

TEST_F(TheApp, empty_path_is_ignored)
{
    app::handle(appmsg::OpenAudioFile{.path = "/a.wav"});
    render();
    ui.calls.clear();
    app::handle(appmsg::OpenAudioFile{.path = ""});
    EXPECT_TRUE(ui.calls.empty());
    EXPECT_STREQ(appstate::audio_file_path(), "/a.wav");
}

TEST_F(TheApp, same_path_does_not_notify)
{
    app::handle(appmsg::OpenAudioFile{.path = "/a.wav"});
    render();
    ui.calls.clear();
    app::handle(appmsg::OpenAudioFile{.path = "/a.wav"});
    EXPECT_TRUE(ui.calls.empty());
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
