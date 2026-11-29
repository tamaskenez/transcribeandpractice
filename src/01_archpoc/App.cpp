#include "App.h"
#include "AppState.h"
#include "UI.h"

#include <meadow/cppext.h>

namespace
{
struct Drag {
    // Circle position minus pointer position at DragBegin.
    int dx, dy;
};
} // namespace

struct AppImpl {
    AppState as;
    UI ui{};

    // Transient interaction state, not part of AppState.
    optional<Drag> drag;

    AppImpl()
    {
        as.x_version.register_version(as.x);
        as.x_version.register_out_of_date_observer([this] {
            if (ui.x_changed) {
                ui.x_changed(ui.ctx);
            }
        });

        as.y_version.register_version(as.y);
        as.y_version.register_out_of_date_observer([this] {
            if (ui.y_changed) {
                ui.y_changed(ui.ctx);
            }
        });

        as.sum.register_updater([this] {
            return as.x.get() + as.y.get();
        });
        as.sum.register_out_of_date_observer([this] {
            if (ui.sum_changed) {
                ui.sum_changed(ui.ctx);
            }
        });
    }

    void set_xy(int x, int y)
    {
        const bool x_too_much = x > appstate::max_x;
        if (x_too_much) {
            x = 0;
        }
        as.y.set(y);
        as.x.set(x);
        // After the update, so the UI sees the final state.
        if (x_too_much && ui.display_alert) {
            ui.display_alert(ui.ctx, "x is too much.");
        }
    }
};

namespace
{
unique_ptr<AppImpl> g;

// The global app, which must have been initialized.
AppImpl& the_app()
{
    DCHECK(g);
    return *g;
}
} // namespace

namespace app
{
void initialize()
{
    CHECK(!g);
    g = std::make_unique<AppImpl>();
}

void set_ui(UI ui)
{
    the_app().ui = ui;
}

void quit()
{
    DCHECK(g);
    g.reset();
}

void handle(appmsg::SetXY msg)
{
    the_app().set_xy(msg.x, msg.y);
}

void handle(appmsg::Mirror)
{
    auto& a = the_app();
    a.set_xy(a.as.y.get(), a.as.x.get());
}

void handle(appmsg::DragBegin msg)
{
    auto& a = the_app();
    a.drag = Drag{.dx = a.as.x.get() - msg.x, .dy = a.as.y.get() - msg.y};
}

void handle(appmsg::DragMove msg)
{
    auto& a = the_app();
    if (!a.drag) {
        return;
    }
    constexpr int max_pos = appstate::canvas_size - 1;
    a.set_xy(std::clamp(msg.x + a.drag->dx, 0, max_pos), std::clamp(msg.y + a.drag->dy, 0, max_pos));
}

void handle(appmsg::DragEnd)
{
    the_app().drag.reset();
}

const AppState& state()
{
    return the_app().as;
}
} // namespace app

namespace appstate
{
int x()
{
    auto& as = the_app().as;
    std::ignore = as.x_version.get();
    return as.x.get();
}

int y()
{
    auto& as = the_app().as;
    std::ignore = as.y_version.get();
    return as.y.get();
}

int sum()
{
    return the_app().as.sum.get();
}
} // namespace appstate
