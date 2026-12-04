#include "AppImpl.h"

#include "app_interface/App.h"
#include "app_interface/UI.h"

namespace
{
unique_ptr<AppImpl> g;
}

AppImpl& the_app()
{
    DCHECK(g);
    return *g;
}

namespace app
{
void initialize(const UI& ui)
{
    CHECK(!g);
    g = std::make_unique<AppImpl>();
    APP.ui = ui;
    ui.open_welcome_window(ui.ctx);
}

void quit()
{
    DCHECK(g);
    g.reset();
}

} // namespace app
