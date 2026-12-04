#include "app_interface/appstate.h"
#include "test_fixture.h"

#include "../utility.h"

#include "AppConstants.h"

#include <magic_enum/magic_enum.hpp>

TEST_F(TheAppF, simple_nav_wave)
{
    app::handle(appmsg::WelcomeWindowOpened{});
    app::handle(0, appmsg::FileOpenCommand{});

    constexpr auto k_filename = "small_audio_file.mp3";
    const auto valid_file = copy_to_string(path_from_string(TEST_DATA_DIR) / k_filename);
    const auto sid = app::k_first_session_id;
    ui.read_all();
    app::handle(0, appmsg::UserPickedFileToOpen{.path = valid_file});
    EXPECT_EQ(ui.next_call(), "close_welcome_window()");
    app::handle(app::k_welcome_window_session_id, appmsg::WindowClosed{});

    EXPECT_EQ(ui.next_call(), format("open_new_session_window({},\"{}\")", sid, valid_file));
    app::handle(sid, appmsg::SessionWindowOpened{.sui = new_session_ui(sid)});

    sessions.at(sid).read_all();

    const auto empty_visualization = appstate::get_simple_nav_wave_visualization(sid);
    EXPECT_EQ(empty_visualization.num_pixels_along_time, 0);
    EXPECT_EQ(empty_visualization.num_pixels_along_amp, 0);
    EXPECT_EQ(empty_visualization.first_item_time_sec, 0);
    EXPECT_EQ(empty_visualization.last_item_time_sec, 0);
    EXPECT_EQ(empty_visualization.min_seconds_per_item, 0);
    EXPECT_EQ(empty_visualization.max_seconds_per_item, INFINITY);
    EXPECT_EQ(empty_visualization.min_amps_px.size(), 1);
    EXPECT_EQ(empty_visualization.min_amps_px[0], 0.0f);
    EXPECT_EQ(empty_visualization.max_amps_px.size(), 1);
    EXPECT_EQ(empty_visualization.max_amps_px[0], 0.0f);

    constexpr int k_time_px = 300;
    constexpr int k_amp_px = 100;
    app::handle(
      sid, appmsg::SetNavigatorWaveDimensions{.num_pixels_along_time = k_time_px, .num_pixels_along_amp = k_amp_px}
    );

    EXPECT_EQ(sessions.at(sid).next_call(), "change_notification(change_target_nav_wave)");

    const auto real_visualization = appstate::get_simple_nav_wave_visualization(sid);

    constexpr auto k_length_sec = 1.384625;

    const auto sec_per_px = k_length_sec / k_time_px;
    EXPECT_EQ(real_visualization.num_pixels_along_time, k_time_px);
    EXPECT_EQ(real_visualization.num_pixels_along_amp, k_amp_px);
    EXPECT_LT(real_visualization.first_item_time_sec, 0);
    EXPECT_GT(real_visualization.last_item_time_sec, k_length_sec);
    EXPECT_LT(real_visualization.min_seconds_per_item, sec_per_px);
    EXPECT_GT(real_visualization.max_seconds_per_item, sec_per_px);
    EXPECT_GT(real_visualization.min_amps_px.size(), k_time_px);
    EXPECT_GT(real_visualization.max_amps_px.size(), k_time_px);
}
