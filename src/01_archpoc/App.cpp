#include "App.h"
#include "AppState.h"
#include "UI.h"
#include "app_global.h"

#include <meadow/cppext.h>

struct AppImpl;

namespace
{
AppImpl* g_app{};
}

struct AppImpl : AppForCpp {
    AppState as;
    UI* ui{};

    void set_ui(UI* ui_arg) override
    {
        ui = ui_arg;
    }

    ~AppImpl() override
    {
        DCHECK(!g_app);
    }

    void handle(const msg::SetXY& msg)
    {
        as.x = msg.x;
        as.y = msg.y;
        if (as.x > 100) {
            ui->display_alert("x is too much.");
            as.x = 0;
        }
        as.sum = as.x + as.y;
    }

    void handle(const msg::Mirror&)
    {
        std::swap(as.x, as.y);
        as.sum = as.x + as.y;
    }

    void notify_changes(const AppState& old) const
    {
        if (!ui) {
            return;
        }
        if (as.x != old.x) {
            ui->x_changed();
        }
        if (as.y != old.y) {
            ui->y_changed();
        }
        if (as.sum != old.sum) {
            ui->sum_changed();
        }
    }

    void receive(const msg::V& x) override
    {
        const AppState old = as;
        std::visit(
          [this](auto&& ax) {
              handle(ax);
          },
          x
        );
        notify_changes(old);
    }

    NODIS const AppState& app_state() const override
    {
        return as;
    }
};

unique_ptr<AppForCpp> make_app_for_cpp(bool set_as_global)
{
    auto a = std::make_unique<AppImpl>();
    if (set_as_global) {
        CHECK(!g_app);
        g_app = a.get();
    }
    return a;
}

unique_ptr<App> make_app(bool set_as_global)
{
    return make_app_for_cpp(set_as_global);
}

void forget_global_app()
{
    g_app = nullptr;
}

void send_to_app(msg::SetXY x)
{
    g_app->receive(x);
}

void send_to_app(msg::Mirror x)
{
    g_app->receive(x);
}

const AppState& get_app_state()
{
    return g_app->as;
}
