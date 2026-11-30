#include "App.h"
#include "AppImpl.h"
#include "AppState.h"
#include "UI.h"

#include <meadow/cppext.h>

namespace
{
unique_ptr<AppImpl> g;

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

const AppState& state()
{
    return the_app().as;
}
} // namespace app
