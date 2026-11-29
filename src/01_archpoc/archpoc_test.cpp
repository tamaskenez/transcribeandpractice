#include <gtest/gtest.h>

#include "App.h"
#include "AppState.h"
#include "UI.h"

#include <string>
#include <vector>

namespace
{
// Records the UI calls. Passed to the UI functions as `ctx`.
struct Recorder {
    std::vector<std::string> alerts;
    std::vector<std::string> changes;
};

Recorder& recorder(void* ctx)
{
    return *static_cast<Recorder*>(ctx);
}

UI recording_ui(Recorder* r)
{
    return UI{
      .ctx = r,
      .display_alert =
        [](void* ctx, const char* s) {
            recorder(ctx).alerts.emplace_back(s);
        },
      .x_changed =
        [](void* ctx) {
            recorder(ctx).changes.emplace_back("x");
        },
      .y_changed =
        [](void* ctx) {
            recorder(ctx).changes.emplace_back("y");
        },
      .sum_changed =
        [](void* ctx) {
            recorder(ctx).changes.emplace_back("sum");
        },
    };
}

using Changes = std::vector<std::string>;

// Reads every field, like a UI that displays all of them. This re-arms the out-of-date observers, so the next change of
// each field is notified again.
void render()
{
    std::ignore = appstate::x();
    std::ignore = appstate::y();
    std::ignore = appstate::sum();
}

// Initializes the global app with a recording UI for the duration of a test, rendered once so that all fields are
// observed.
class ArchPoc : public ::testing::Test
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

TEST(ArchPocNoFixture, initialize_and_quit)
{
    app::initialize();
    EXPECT_EQ(appstate::x(), 100);
    app::quit();
    // Can be initialized again after quit.
    app::initialize();
    app::quit();
}

TEST(ArchPocNoFixture, works_without_ui)
{
    app::initialize();
    app::handle(appmsg::SetXY{.x = 200, .y = 1});
    EXPECT_EQ(appstate::x(), 0);
    app::handle(appmsg::Mirror{});
    EXPECT_EQ(appstate::x(), 1);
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
    EXPECT_EQ(appstate::x(), 100);
    EXPECT_EQ(appstate::y(), 100);
    EXPECT_EQ(appstate::sum(), 200);
}

TEST_F(ArchPoc, set_xy_within_limit)
{
    app::handle(appmsg::SetXY{.x = 3, .y = 7});
    EXPECT_EQ(appstate::x(), 3);
    EXPECT_EQ(appstate::y(), 7);
    EXPECT_EQ(appstate::sum(), 10);
    EXPECT_TRUE(ui.alerts.empty());
}

TEST_F(ArchPoc, set_xy_at_limit_does_not_alert)
{
    app::handle(appmsg::SetXY{.x = appstate::max_x, .y = 1});
    EXPECT_EQ(appstate::x(), appstate::max_x);
    EXPECT_EQ(appstate::y(), 1);
    EXPECT_EQ(appstate::sum(), appstate::max_x + 1);
    EXPECT_TRUE(ui.alerts.empty());
}

TEST_F(ArchPoc, set_xy_over_limit_alerts_and_resets_x)
{
    app::handle(appmsg::SetXY{.x = appstate::max_x + 1, .y = 5});
    EXPECT_EQ(appstate::x(), 0);
    EXPECT_EQ(appstate::y(), 5);
    // sum is computed from the reset x, not the requested one.
    EXPECT_EQ(appstate::sum(), 5);
    ASSERT_EQ(ui.alerts.size(), 1u);
    EXPECT_EQ(ui.alerts[0], "x is too much.");
}

TEST_F(ArchPoc, alert_sees_updated_state)
{
    struct Seen {
        int x, y, sum;
    };
    Seen seen{};
    app::set_ui(
      UI{
        .ctx = &seen,
        .display_alert = [](void* ctx, const char*) {
            *static_cast<Seen*>(ctx) = Seen{.x = appstate::x(), .y = appstate::y(), .sum = appstate::sum()};
        },
      }
    );
    app::handle(appmsg::SetXY{.x = appstate::max_x + 1, .y = 5});
    EXPECT_EQ(seen.x, 0);
    EXPECT_EQ(seen.y, 5);
    EXPECT_EQ(seen.sum, 5);
}

TEST_F(ArchPoc, set_ui_replaces_previous_ui)
{
    int alerts2 = 0;
    app::set_ui(
      UI{
        .ctx = &alerts2,
        .display_alert = [](void* ctx, const char*) {
            ++*static_cast<int*>(ctx);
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
    render();
    ui.changes.clear();
    app::set_ui(
      UI{
        .ctx = &ui,
        .x_changed = [](void* ctx) {
            recorder(ctx).changes.emplace_back("x");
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
    EXPECT_EQ(appstate::x(), 2);
    EXPECT_EQ(appstate::y(), 1);
    EXPECT_EQ(appstate::sum(), 3);
    app::handle(appmsg::Mirror{});
    EXPECT_EQ(appstate::x(), 1);
    EXPECT_EQ(appstate::y(), 2);
}

TEST_F(ArchPoc, sum_tracks_successive_set_xy)
{
    app::handle(appmsg::SetXY{.x = 1, .y = 2});
    EXPECT_EQ(appstate::sum(), 3);
    app::handle(appmsg::SetXY{.x = -5, .y = 40});
    EXPECT_EQ(appstate::sum(), 35);
    app::handle(appmsg::SetXY{.x = 0, .y = 0});
    EXPECT_EQ(appstate::sum(), 0);
}

TEST_F(ArchPoc, set_xy_notifies_changed_fields_only)
{
    app::handle(appmsg::SetXY{.x = 100, .y = 5});
    EXPECT_EQ(ui.changes, (Changes{"y", "sum"}));
    render();
    ui.changes.clear();
    // The order follows set_xy, which sets y first. sum is notified once, when its first input changes.
    app::handle(appmsg::SetXY{.x = 50, .y = 55});
    EXPECT_EQ(ui.changes, (Changes{"y", "sum", "x"}));
    render();
    ui.changes.clear();
    app::handle(appmsg::SetXY{.x = 50, .y = 55});
    EXPECT_TRUE(ui.changes.empty());
}

TEST_F(ArchPoc, mirror_notifies_x_y_and_sum)
{
    app::handle(appmsg::SetXY{.x = 1, .y = 2});
    render();
    ui.changes.clear();
    // sum is notified because its inputs changed, although its value is the same: the notification means "out of
    // date", not "different".
    app::handle(appmsg::Mirror{});
    EXPECT_EQ(ui.changes, (Changes{"y", "sum", "x"}));
    EXPECT_EQ(appstate::sum(), 3);
    app::handle(appmsg::SetXY{.x = 3, .y = 3});
    render();
    ui.changes.clear();
    app::handle(appmsg::Mirror{});
    EXPECT_TRUE(ui.changes.empty());
}

TEST_F(ArchPoc, field_is_notified_once_until_read)
{
    app::handle(appmsg::SetXY{.x = 1, .y = 100});
    EXPECT_EQ(ui.changes, (Changes{"x", "sum"}));
    ui.changes.clear();
    // Not read since the last notification, so no new one.
    app::handle(appmsg::SetXY{.x = 2, .y = 100});
    EXPECT_TRUE(ui.changes.empty());
    // Reading x re-arms only x.
    EXPECT_EQ(appstate::x(), 2);
    app::handle(appmsg::SetXY{.x = 3, .y = 100});
    EXPECT_EQ(ui.changes, (Changes{"x"}));
}

#ifndef NDEBUG
// The callbacks are called while the state is being modified, so they must not read it. A UI only records that the
// field changed and reads it later (e.g. SwiftUI's withMutation).
class ArchPocUiDeathTest : public ArchPoc
{
};

TEST_F(ArchPocUiDeathTest, reading_state_in_callback_is_rejected)
{
    app::set_ui(
      UI{
        .sum_changed = [](void*) {
            std::ignore = appstate::sum();
        },
      }
    );
    EXPECT_DEATH(app::handle(appmsg::SetXY{.x = 1, .y = 1}), "");
}
#endif

TEST_F(ArchPoc, drag_keeps_grab_offset)
{
    app::handle(appmsg::SetXY{.x = 50, .y = 60});
    // Grab the circle 3 right and 4 below its center.
    app::handle(appmsg::DragBegin{.x = 53, .y = 64});
    EXPECT_EQ(appstate::x(), 50);
    EXPECT_EQ(appstate::y(), 60);
    app::handle(appmsg::DragMove{.x = 43, .y = 84});
    EXPECT_EQ(appstate::x(), 40);
    EXPECT_EQ(appstate::y(), 80);
    EXPECT_EQ(appstate::sum(), 120);
    app::handle(appmsg::DragEnd{});
    EXPECT_EQ(appstate::x(), 40);
    EXPECT_EQ(appstate::y(), 80);
}

TEST_F(ArchPoc, drag_move_without_drag_is_ignored)
{
    app::handle(appmsg::DragMove{.x = 10, .y = 10});
    EXPECT_EQ(appstate::x(), 100);
    EXPECT_EQ(appstate::y(), 100);

    app::handle(appmsg::DragBegin{.x = 100, .y = 100});
    app::handle(appmsg::DragEnd{});
    app::handle(appmsg::DragMove{.x = 10, .y = 10});
    EXPECT_EQ(appstate::x(), 100);
    EXPECT_EQ(appstate::y(), 100);
    EXPECT_TRUE(ui.changes.empty());
}

TEST_F(ArchPoc, drag_clamps_to_canvas)
{
    app::handle(appmsg::SetXY{.x = 50, .y = 50});
    app::handle(appmsg::DragBegin{.x = 50, .y = 50});
    app::handle(appmsg::DragMove{.x = -20, .y = 1000});
    EXPECT_EQ(appstate::x(), 0);
    EXPECT_EQ(appstate::y(), appstate::canvas_size - 1);
}

TEST_F(ArchPoc, drag_applies_set_xy_rules)
{
    app::handle(appmsg::SetXY{.x = 90, .y = 50});
    app::handle(appmsg::DragBegin{.x = 90, .y = 50});
    app::handle(appmsg::DragMove{.x = 120, .y = 50});
    EXPECT_EQ(appstate::x(), 0);
    EXPECT_EQ(appstate::y(), 50);
    EXPECT_EQ(appstate::sum(), 50);
    ASSERT_EQ(ui.alerts.size(), 1u);
    // The grab offset is relative to the drag start, the reset doesn't affect it.
    app::handle(appmsg::DragMove{.x = 80, .y = 50});
    EXPECT_EQ(appstate::x(), 80);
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
    EXPECT_EQ(appstate::x(), 100);
}
