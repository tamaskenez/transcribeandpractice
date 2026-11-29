#include <gtest/gtest.h>

#include "App.h"
#include "AppState.h"
#include "UI.h"

#include <string>
#include <vector>

namespace
{
// Records the UI calls. Passed to the UI functions as `context`.
struct Recorder {
    std::vector<std::string> alerts;
    std::vector<std::string> changes;
};

Recorder& recorder(void* context)
{
    return *static_cast<Recorder*>(context);
}

UI recording_ui(Recorder* r)
{
    return UI{
      .context = r,
      .display_alert =
        [](void* context, const char* s) {
            recorder(context).alerts.emplace_back(s);
        },
      .x_changed =
        [](void* context) {
            recorder(context).changes.emplace_back("x");
        },
      .y_changed =
        [](void* context) {
            recorder(context).changes.emplace_back("y");
        },
      .sum_changed =
        [](void* context) {
            recorder(context).changes.emplace_back("sum");
        },
    };
}

using Changes = std::vector<std::string>;

// Initializes the global app with a recording UI for the duration of a test.
class ArchPoc : public ::testing::Test
{
protected:
    Recorder ui;

    void SetUp() override
    {
        app::initialize();
        app::set_ui(recording_ui(&ui));
    }

    void TearDown() override
    {
        app::quit();
    }
};
} // namespace

TEST(ArchPocNoFixture, initialize_and_quit)
{
    EXPECT_TRUE(app::initialize());
    EXPECT_EQ(app::state().x.get(), 100);
    app::quit();
    // Can be initialized again after quit.
    EXPECT_TRUE(app::initialize());
    app::quit();
}

TEST(ArchPocNoFixture, works_without_ui)
{
    app::initialize();
    app::handle(appmsg::SetXY{.x = 200, .y = 1});
    EXPECT_EQ(app::state().x.get(), 0);
    app::handle(appmsg::Mirror{});
    EXPECT_EQ(app::state().x.get(), 1);
    app::quit();
}

TEST(ArchPocDeathTest, second_initialize_is_rejected)
{
    app::initialize();
    EXPECT_DEATH(app::initialize(), "");
    app::quit();
}

TEST_F(ArchPoc, initial_state)
{
    const auto& s = app::state();
    EXPECT_EQ(s.x.get(), 100);
    EXPECT_EQ(s.y.get(), 100);
    EXPECT_EQ(s.sum.get(), 200);
}

TEST_F(ArchPoc, set_xy_within_limit)
{
    app::handle(appmsg::SetXY{.x = 3, .y = 7});
    EXPECT_EQ(app::state().x.get(), 3);
    EXPECT_EQ(app::state().y.get(), 7);
    EXPECT_EQ(app::state().sum.get(), 10);
    EXPECT_TRUE(ui.alerts.empty());
}

TEST_F(ArchPoc, set_xy_at_limit_does_not_alert)
{
    app::handle(appmsg::SetXY{.x = 100, .y = 1});
    EXPECT_EQ(app::state().x.get(), 100);
    EXPECT_EQ(app::state().y.get(), 1);
    EXPECT_EQ(app::state().sum.get(), 101);
    EXPECT_TRUE(ui.alerts.empty());
}

TEST_F(ArchPoc, set_xy_over_limit_alerts_and_resets_x)
{
    app::handle(appmsg::SetXY{.x = 101, .y = 5});
    EXPECT_EQ(app::state().x.get(), 0);
    EXPECT_EQ(app::state().y.get(), 5);
    // sum is computed from the reset x, not the requested one.
    EXPECT_EQ(app::state().sum.get(), 5);
    ASSERT_EQ(ui.alerts.size(), 1u);
    EXPECT_EQ(ui.alerts[0], "x is too much.");
}

TEST_F(ArchPoc, set_ui_replaces_previous_ui)
{
    int alerts2 = 0;
    app::set_ui(
      UI{
        .context = &alerts2,
        .display_alert = [](void* context, const char*) {
            ++*static_cast<int*>(context);
        },
      }
    );
    app::handle(appmsg::SetXY{.x = 1000, .y = 0});
    EXPECT_TRUE(ui.alerts.empty());
    EXPECT_TRUE(ui.changes.empty());
    EXPECT_EQ(alerts2, 1);
}

TEST_F(ArchPoc, null_ui_pointers_are_skipped)
{
    app::handle(appmsg::SetXY{.x = 1, .y = 1}); // Set x != 0, the test call makes x zero.
    std::ignore = app::state().x_version.get(); // Read to make it up-to-date.
    app::set_ui(
      UI{
        .context = &ui,
        .x_changed = [](void* context) {
            recorder(context).changes.emplace_back("x");
        },
      }
    );
    // x, y and sum change and there's an alert, but only x_changed is provided.
    app::handle(appmsg::SetXY{.x = 1000, .y = 3});
    EXPECT_EQ(ui.changes, (Changes{"x"}));
    EXPECT_TRUE(ui.alerts.empty());
}

TEST_F(ArchPoc, mirror_swaps_x_and_y)
{
    app::handle(appmsg::SetXY{.x = 1, .y = 2});
    app::handle(appmsg::Mirror{});
    EXPECT_EQ(app::state().x.get(), 2);
    EXPECT_EQ(app::state().y.get(), 1);
    EXPECT_EQ(app::state().sum.get(), 3);
    app::handle(appmsg::Mirror{});
    EXPECT_EQ(app::state().x.get(), 1);
    EXPECT_EQ(app::state().y.get(), 2);
}

TEST_F(ArchPoc, sum_tracks_successive_set_xy)
{
    app::handle(appmsg::SetXY{.x = 1, .y = 2});
    EXPECT_EQ(app::state().sum.get(), 3);
    app::handle(appmsg::SetXY{.x = -5, .y = 40});
    EXPECT_EQ(app::state().sum.get(), 35);
    app::handle(appmsg::SetXY{.x = 0, .y = 0});
    EXPECT_EQ(app::state().sum.get(), 0);
}

TEST_F(ArchPoc, set_xy_notifies_changed_fields_only)
{
    app::handle(appmsg::SetXY{.x = 100, .y = 5});
    EXPECT_EQ(ui.changes, (Changes{"y", "sum"}));
    ui.changes.clear();
    app::handle(appmsg::SetXY{.x = 50, .y = 55});
    EXPECT_EQ(ui.changes, (Changes{"x", "y"}));
    ui.changes.clear();
    app::handle(appmsg::SetXY{.x = 50, .y = 55});
    EXPECT_TRUE(ui.changes.empty());
}

TEST_F(ArchPoc, mirror_notifies_x_and_y_but_not_sum)
{
    app::handle(appmsg::SetXY{.x = 1, .y = 2});
    ui.changes.clear();
    app::handle(appmsg::Mirror{});
    EXPECT_EQ(ui.changes, (Changes{"x", "y"}));
    ui.changes.clear();
    app::handle(appmsg::SetXY{.x = 3, .y = 3});
    ui.changes.clear();
    app::handle(appmsg::Mirror{});
    EXPECT_TRUE(ui.changes.empty());
}

TEST_F(ArchPoc, notifications_are_sent_after_state_is_updated)
{
    struct Seen {
        int x, y, sum;
    } seen{};
    app::set_ui(
      UI{
        .context = &seen,
        .sum_changed = [](void* context) {
            const auto& as = app::state();
            *static_cast<Seen*>(context) = Seen{.x = as.x.get(), .y = as.y.get(), .sum = as.sum.get()};
        },
      }
    );
    app::handle(appmsg::SetXY{.x = 101, .y = 7});
    EXPECT_EQ(seen.x, 0);
    EXPECT_EQ(seen.y, 7);
    EXPECT_EQ(seen.sum, 7);
}

TEST_F(ArchPoc, drag_keeps_grab_offset)
{
    app::handle(appmsg::SetXY{.x = 50, .y = 60});
    // Grab the circle 3 right and 4 below its center.
    app::handle(appmsg::DragBegin{.x = 53, .y = 64});
    EXPECT_EQ(app::state().x.get(), 50);
    EXPECT_EQ(app::state().y.get(), 60);
    app::handle(appmsg::DragMove{.x = 43, .y = 84});
    EXPECT_EQ(app::state().x.get(), 40);
    EXPECT_EQ(app::state().y.get(), 80);
    EXPECT_EQ(app::state().sum.get(), 120);
    app::handle(appmsg::DragEnd{});
    EXPECT_EQ(app::state().x.get(), 40);
    EXPECT_EQ(app::state().y.get(), 80);
}

TEST_F(ArchPoc, drag_move_without_drag_is_ignored)
{
    app::handle(appmsg::DragMove{.x = 10, .y = 10});
    EXPECT_EQ(app::state().x.get(), 100);
    EXPECT_EQ(app::state().y.get(), 100);

    app::handle(appmsg::DragBegin{.x = 100, .y = 100});
    app::handle(appmsg::DragEnd{});
    app::handle(appmsg::DragMove{.x = 10, .y = 10});
    EXPECT_EQ(app::state().x.get(), 100);
    EXPECT_EQ(app::state().y.get(), 100);
    EXPECT_TRUE(ui.changes.empty());
}

TEST_F(ArchPoc, drag_clamps_to_canvas)
{
    app::handle(appmsg::SetXY{.x = 50, .y = 50});
    app::handle(appmsg::DragBegin{.x = 50, .y = 50});
    app::handle(appmsg::DragMove{.x = -20, .y = 1000});
    EXPECT_EQ(app::state().x.get(), 0);
    EXPECT_EQ(app::state().y.get(), canvas_size - 1);
}

TEST_F(ArchPoc, drag_applies_set_xy_rules)
{
    app::handle(appmsg::SetXY{.x = 90, .y = 50});
    app::handle(appmsg::DragBegin{.x = 90, .y = 50});
    app::handle(appmsg::DragMove{.x = 120, .y = 50});
    EXPECT_EQ(app::state().x.get(), 0);
    EXPECT_EQ(app::state().y.get(), 50);
    EXPECT_EQ(app::state().sum.get(), 50);
    ASSERT_EQ(ui.alerts.size(), 1u);
    // The grab offset is relative to the drag start, the reset doesn't affect it.
    app::handle(appmsg::DragMove{.x = 80, .y = 50});
    EXPECT_EQ(app::state().x.get(), 80);
}

TEST_F(ArchPoc, drag_notifies_changes)
{
    app::handle(appmsg::DragBegin{.x = 100, .y = 100});
    EXPECT_TRUE(ui.changes.empty());
    app::handle(appmsg::DragMove{.x = 90, .y = 100});
    EXPECT_EQ(ui.changes, (Changes{"x", "sum"}));
}

TEST_F(ArchPoc, quit_and_initialize_resets_drag)
{
    app::handle(appmsg::DragBegin{.x = 100, .y = 100});
    app::quit();
    app::initialize();
    app::set_ui(recording_ui(&ui));
    app::handle(appmsg::DragMove{.x = 10, .y = 10});
    EXPECT_EQ(app::state().x.get(), 100);
}
