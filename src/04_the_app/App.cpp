#include "App.h"
#include "AppImpl.h"
#include "UI.h"

#include <meadow/cppext.h>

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
