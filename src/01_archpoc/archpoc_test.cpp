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

    void display_alert(const char* s) override
    {
        alerts.emplace_back(s);
    }
};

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
