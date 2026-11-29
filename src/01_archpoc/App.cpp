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

    void set_xy(int x, int y)
    {
        as.x = x;
        as.y = y;
        if (as.x > 100) {
            if (ui.display_alert) {
                ui.display_alert("x is too much.");
            }
            as.x = 0;
        }
        as.sum = as.x + as.y;
    }
};

namespace
{
unique_ptr<AppImpl> g;

// Temporary, until we introduce rse::ReactiveStateEngine
struct Notifier {
    AppState old;

    Notifier()
        : old(g->as)
    {
    }

    ~Notifier()
    {
        const auto& ui = g->ui;
        const auto& as = g->as;
        if (as.x != old.x && ui.x_changed) {
            ui.x_changed();
        }
        if (as.y != old.y && ui.y_changed) {
            ui.y_changed();
        }
        if (as.sum != old.sum && ui.sum_changed) {
            ui.sum_changed();
        }
    }
};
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
    Notifier notifier;
    g->set_xy(msg.x, msg.y);
}

void handle(appmsg::Mirror)
{
    Notifier notifier;
    auto& as = g->as;
    std::swap(as.x, as.y);
    as.sum = as.x + as.y;
}

void handle(appmsg::DragBegin msg)
{
    Notifier notifier;
    auto& as = g->as;
    g->drag = Drag{.dx = as.x - msg.x, .dy = as.y - msg.y};
}

void handle(appmsg::DragMove msg)
{
    Notifier notifier;
    if (!g->drag) {
        return;
    }
    g->set_xy(std::clamp(msg.x + g->drag->dx, 0, canvas_size - 1), std::clamp(msg.y + g->drag->dy, 0, canvas_size - 1));
}

void handle(appmsg::DragEnd)
{
    Notifier notifier;
    g->drag.reset();
}

const AppState& state()
{
    return g->as;
}
} // namespace app
