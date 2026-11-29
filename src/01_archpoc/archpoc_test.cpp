#include <gtest/gtest.h>

#include "App.h"
#include "AppState.h"
#include "UI.h"
#include "app_global.h"

#include <string>
#include <vector>

namespace
{
class FakeUI : public UI
{
public:
    std::vector<std::string> alerts;
    std::vector<std::string> changes;

    void display_alert(const char* s) override
    {
        alerts.emplace_back(s);
    }

    void x_changed() override
    {
        changes.emplace_back("x");
    }

    void y_changed() override
    {
        changes.emplace_back("y");
    }

    void sum_changed() override
    {
        changes.emplace_back("sum");
    }
};

using Changes = std::vector<std::string>;

// Owns a global app for the duration of a test and unregisters it before destruction.
struct GlobalApp {
    std::unique_ptr<AppForCpp> app = make_app_for_cpp(true);

    ~GlobalApp()
    {
        forget_global_app();
    }
};
} // namespace

TEST(ArchPoc, AlwaysPasses)
{
    EXPECT_TRUE(true);
}

TEST(ArchPoc, create_and_destroy_app)
{
    auto a = make_app_for_cpp(true);
    EXPECT_TRUE(a);
    EXPECT_EQ(&a->app_state(), &get_app_state());
    forget_global_app();
    a.reset();
}

TEST(ArchPoc, make_app_returns_app_that_can_be_global)
{
    auto a = make_app(true);
    ASSERT_TRUE(a);
    EXPECT_EQ(get_app_state().x, 100);
    forget_global_app();
}

TEST(ArchPoc, non_global_apps_can_coexist)
{
    auto a = make_app_for_cpp(false);
    auto b = make_app_for_cpp(false);
    ASSERT_TRUE(a);
    ASSERT_TRUE(b);
    EXPECT_NE(&a->app_state(), &b->app_state());
    // A global app can still be registered alongside them.
    GlobalApp g;
    EXPECT_EQ(&g.app->app_state(), &get_app_state());
}

TEST(ArchPocDeathTest, second_global_app_is_rejected)
{
    GlobalApp g;
    EXPECT_DEATH((void)make_app_for_cpp(true), "");
}

TEST(ArchPoc, initial_state)
{
    auto a = make_app_for_cpp(false);
    const auto& s = a->app_state();
    EXPECT_EQ(s.x, 100);
    EXPECT_EQ(s.y, 100);
    EXPECT_EQ(s.sum, 200);
}

TEST(ArchPoc, set_xy_within_limit)
{
    FakeUI ui;
    auto a = make_app_for_cpp(false);
    a->set_ui(&ui);
    a->receive(msg::SetXY{.x = 3, .y = 7});
    EXPECT_EQ(a->app_state().x, 3);
    EXPECT_EQ(a->app_state().y, 7);
    EXPECT_EQ(a->app_state().sum, 10);
    EXPECT_TRUE(ui.alerts.empty());
}

TEST(ArchPoc, set_xy_at_limit_does_not_alert)
{
    FakeUI ui;
    auto a = make_app_for_cpp(false);
    a->set_ui(&ui);
    a->receive(msg::SetXY{.x = 100, .y = 1});
    EXPECT_EQ(a->app_state().x, 100);
    EXPECT_EQ(a->app_state().y, 1);
    EXPECT_EQ(a->app_state().sum, 101);
    EXPECT_TRUE(ui.alerts.empty());
}

TEST(ArchPoc, set_xy_over_limit_alerts_and_resets_x)
{
    FakeUI ui;
    auto a = make_app_for_cpp(false);
    a->set_ui(&ui);
    a->receive(msg::SetXY{.x = 101, .y = 5});
    EXPECT_EQ(a->app_state().x, 0);
    EXPECT_EQ(a->app_state().y, 5);
    // sum is computed from the reset x, not the requested one.
    EXPECT_EQ(a->app_state().sum, 5);
    ASSERT_EQ(ui.alerts.size(), 1u);
    EXPECT_EQ(ui.alerts[0], "x is too much.");
}

TEST(ArchPoc, set_ui_replaces_previous_ui)
{
    FakeUI ui1;
    FakeUI ui2;
    auto a = make_app_for_cpp(false);
    a->set_ui(&ui1);
    a->set_ui(&ui2);
    a->receive(msg::SetXY{.x = 1000, .y = 0});
    EXPECT_TRUE(ui1.alerts.empty());
    EXPECT_EQ(ui2.alerts.size(), 1u);
}

TEST(ArchPoc, mirror_swaps_x_and_y)
{
    auto a = make_app_for_cpp(false);
    a->receive(msg::SetXY{.x = 1, .y = 2});
    a->receive(msg::Mirror{});
    EXPECT_EQ(a->app_state().x, 2);
    EXPECT_EQ(a->app_state().y, 1);
    EXPECT_EQ(a->app_state().sum, 3);
    a->receive(msg::Mirror{});
    EXPECT_EQ(a->app_state().x, 1);
    EXPECT_EQ(a->app_state().y, 2);
}

TEST(ArchPoc, receive_dispatches_variant)
{
    auto a = make_app_for_cpp(false);
    const msg::V msgs[] = {
      msg::SetXY{.x = 10, .y = 20},
      msg::Mirror{}
    };
    for (const auto& m : msgs) {
        a->receive(m);
    }
    EXPECT_EQ(a->app_state().x, 20);
    EXPECT_EQ(a->app_state().y, 10);
    EXPECT_EQ(a->app_state().sum, 30);
}

TEST(ArchPoc, sum_tracks_successive_set_xy)
{
    auto a = make_app_for_cpp(false);
    a->receive(msg::SetXY{.x = 1, .y = 2});
    EXPECT_EQ(a->app_state().sum, 3);
    a->receive(msg::SetXY{.x = -5, .y = 40});
    EXPECT_EQ(a->app_state().sum, 35);
    a->receive(msg::SetXY{.x = 0, .y = 0});
    EXPECT_EQ(a->app_state().sum, 0);
}

TEST(ArchPoc, global_send_to_app_reaches_global_app)
{
    FakeUI ui;
    GlobalApp g;
    g.app->set_ui(&ui);

    send_to_app(msg::SetXY{.x = 4, .y = 9});
    EXPECT_EQ(get_app_state().x, 4);
    EXPECT_EQ(get_app_state().y, 9);
    EXPECT_EQ(get_app_state().sum, 13);

    send_to_app(msg::Mirror{});
    EXPECT_EQ(get_app_state().x, 9);
    EXPECT_EQ(get_app_state().y, 4);

    send_to_app(msg::SetXY{.x = 200, .y = 0});
    EXPECT_EQ(get_app_state().x, 0);
    EXPECT_EQ(get_app_state().sum, 0);
    EXPECT_EQ(ui.alerts.size(), 1u);
}

TEST(ArchPoc, set_xy_notifies_changed_fields_only)
{
    FakeUI ui;
    auto a = make_app_for_cpp(false);
    a->set_ui(&ui);
    a->receive(msg::SetXY{.x = 100, .y = 5});
    EXPECT_EQ(ui.changes, (Changes{"y", "sum"}));
    ui.changes.clear();
    a->receive(msg::SetXY{.x = 50, .y = 55});
    EXPECT_EQ(ui.changes, (Changes{"x", "y"}));
    ui.changes.clear();
    a->receive(msg::SetXY{.x = 50, .y = 55});
    EXPECT_TRUE(ui.changes.empty());
}

TEST(ArchPoc, mirror_notifies_x_and_y_but_not_sum)
{
    FakeUI ui;
    auto a = make_app_for_cpp(false);
    a->set_ui(&ui);
    a->receive(msg::SetXY{.x = 1, .y = 2});
    ui.changes.clear();
    a->receive(msg::Mirror{});
    EXPECT_EQ(ui.changes, (Changes{"x", "y"}));
    ui.changes.clear();
    a->receive(msg::SetXY{.x = 3, .y = 3});
    ui.changes.clear();
    a->receive(msg::Mirror{});
    EXPECT_TRUE(ui.changes.empty());
}

TEST(ArchPoc, notifications_are_sent_after_state_is_updated)
{
    struct CheckingUI : FakeUI {
        const AppForCpp* app{};
        AppState seen{};
        void sum_changed() override
        {
            seen = app->app_state();
        }
    };
    CheckingUI ui;
    auto a = make_app_for_cpp(false);
    ui.app = a.get();
    a->set_ui(&ui);
    a->receive(msg::SetXY{.x = 101, .y = 7});
    EXPECT_EQ(ui.seen.x, 0);
    EXPECT_EQ(ui.seen.y, 7);
    EXPECT_EQ(ui.seen.sum, 7);
}

TEST(ArchPoc, global_send_to_app_notifies_ui)
{
    FakeUI ui;
    GlobalApp g;
    g.app->set_ui(&ui);
    send_to_app(msg::SetXY{.x = 4, .y = 9});
    EXPECT_EQ(ui.changes, (Changes{"x", "y", "sum"}));
}

TEST(ArchPoc, drag_keeps_grab_offset)
{
    FakeUI ui;
    auto a = make_app_for_cpp(false);
    a->set_ui(&ui);
    a->receive(msg::SetXY{.x = 50, .y = 60});
    // Grab the circle 3 right and 4 below its center.
    a->receive(msg::DragBegin{.x = 53, .y = 64});
    EXPECT_EQ(a->app_state().x, 50);
    EXPECT_EQ(a->app_state().y, 60);
    a->receive(msg::DragMove{.x = 43, .y = 84});
    EXPECT_EQ(a->app_state().x, 40);
    EXPECT_EQ(a->app_state().y, 80);
    EXPECT_EQ(a->app_state().sum, 120);
    a->receive(msg::DragEnd{});
    EXPECT_EQ(a->app_state().x, 40);
    EXPECT_EQ(a->app_state().y, 80);
}

TEST(ArchPoc, drag_move_without_drag_is_ignored)
{
    FakeUI ui;
    auto a = make_app_for_cpp(false);
    a->set_ui(&ui);
    a->receive(msg::DragMove{.x = 10, .y = 10});
    EXPECT_EQ(a->app_state().x, 100);
    EXPECT_EQ(a->app_state().y, 100);

    a->receive(msg::DragBegin{.x = 100, .y = 100});
    a->receive(msg::DragEnd{});
    a->receive(msg::DragMove{.x = 10, .y = 10});
    EXPECT_EQ(a->app_state().x, 100);
    EXPECT_EQ(a->app_state().y, 100);
    EXPECT_TRUE(ui.changes.empty());
}

TEST(ArchPoc, drag_clamps_to_canvas)
{
    FakeUI ui;
    auto a = make_app_for_cpp(false);
    a->set_ui(&ui);
    a->receive(msg::SetXY{.x = 50, .y = 50});
    a->receive(msg::DragBegin{.x = 50, .y = 50});
    a->receive(msg::DragMove{.x = -20, .y = 1000});
    EXPECT_EQ(a->app_state().x, 0);
    EXPECT_EQ(a->app_state().y, canvas_size - 1);
}

TEST(ArchPoc, drag_applies_set_xy_rules)
{
    FakeUI ui;
    auto a = make_app_for_cpp(false);
    a->set_ui(&ui);
    a->receive(msg::SetXY{.x = 90, .y = 50});
    a->receive(msg::DragBegin{.x = 90, .y = 50});
    a->receive(msg::DragMove{.x = 120, .y = 50});
    EXPECT_EQ(a->app_state().x, 0);
    EXPECT_EQ(a->app_state().y, 50);
    EXPECT_EQ(a->app_state().sum, 50);
    ASSERT_EQ(ui.alerts.size(), 1u);
    // The grab offset is relative to the drag start, the reset doesn't affect it.
    a->receive(msg::DragMove{.x = 80, .y = 50});
    EXPECT_EQ(a->app_state().x, 80);
}

TEST(ArchPoc, drag_notifies_changes)
{
    FakeUI ui;
    auto a = make_app_for_cpp(false);
    a->set_ui(&ui);
    a->receive(msg::DragBegin{.x = 100, .y = 100});
    EXPECT_TRUE(ui.changes.empty());
    a->receive(msg::DragMove{.x = 90, .y = 100});
    EXPECT_EQ(ui.changes, (Changes{"x", "sum"}));
}

TEST(ArchPoc, global_send_to_app_drag)
{
    FakeUI ui;
    GlobalApp g;
    g.app->set_ui(&ui);
    send_to_app(msg::DragBegin{.x = 100, .y = 100});
    send_to_app(msg::DragMove{.x = 10, .y = 20});
    send_to_app(msg::DragEnd{});
    EXPECT_EQ(get_app_state().x, 10);
    EXPECT_EQ(get_app_state().y, 20);
}
