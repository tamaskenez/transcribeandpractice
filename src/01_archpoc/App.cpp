#include "App.h"
#include "AppState.h"
#include "UI.h"

#include <meadow/cppext.h>
#include <meadow/rse/ReactiveStateEngine.h>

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
                ui.x_changed(ui.context);
            }
        });

        as.y_version.register_version(as.y);
        as.y_version.register_out_of_date_observer([this] {
            if (ui.y_changed) {
                ui.y_changed(ui.context);
            }
        });

        as.sum.register_updater([this] {
            return as.x.get() + as.y.get();
        });
        as.sum.register_out_of_date_observer([this] {
            if (ui.sum_changed) {
                ui.sum_changed(ui.context);
            }
        });
    }

    void set_xy(int x, int y)
    {
        as.y.set(y);
        if (x > 100) {
            if (ui.display_alert) {
                ui.display_alert(ui.context, "x is too much.");
            }
            x = 0;
        }
        as.x.set(x);
    }
};

namespace
{
unique_ptr<AppImpl> g;
} // namespace

namespace app
{
bool initialize()
{
    CHECK(!g);
    g = std::make_unique<AppImpl>();
    return true;
}

void set_ui(UI ui)
{
    g->ui = ui;
}

void quit()
{
    DCHECK(g);
    g.reset();
}

void handle(appmsg::SetXY msg)
{
    g->set_xy(msg.x, msg.y);
}

void handle(appmsg::Mirror)
{
    auto& as = g->as;
    g->set_xy(as.y.get(), as.x.get());
}

void handle(appmsg::DragBegin msg)
{
    auto& as = g->as;
    g->drag = Drag{.dx = as.x.get() - msg.x, .dy = as.y.get() - msg.y};
}

void handle(appmsg::DragMove msg)
{
    if (!g->drag) {
        return;
    }
    g->set_xy(std::clamp(msg.x + g->drag->dx, 0, canvas_size - 1), std::clamp(msg.y + g->drag->dy, 0, canvas_size - 1));
}

void handle(appmsg::DragEnd)
{
    g->drag.reset();
}

const AppState& state()
{
    return g->as;
}
} // namespace app

namespace appstate
{
int x()
{
    std::ignore = g->as.x_version.get();
    return g->as.x.get();
}

int y()
{
    std::ignore = g->as.y_version.get();
    return g->as.y.get();
}

int sum()
{
    return g->as.sum.get();
}
} // namespace appstate
