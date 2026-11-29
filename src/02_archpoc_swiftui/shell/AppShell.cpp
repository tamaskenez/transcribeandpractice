#include "AppShell.h"

#include "App.h"
#include "UI.h"

#include <meadow/cppext.h>

namespace
{
class CallbackUI : public UI
{
public:
    explicit CallbackUI(UICallbacks callbacks_arg)
        : callbacks(callbacks_arg)
    {
    }

    void display_alert(const char* s) override
    {
        callbacks.display_alert(s);
    }

    void x_changed() override
    {
        callbacks.x_changed();
    }

    void y_changed() override
    {
        callbacks.y_changed();
    }

    void sum_changed() override
    {
        callbacks.sum_changed();
    }

private:
    UICallbacks callbacks;
};

struct Shell {
    CallbackUI ui;
};

Shell* g_shell{};
} // namespace

void start_app_shell(UICallbacks callbacks)
{
    CHECK(!g_shell);
    app::initialize();
    g_shell = new Shell{.ui = CallbackUI(callbacks)};
    app::set_ui(&g_shell->ui);
}

void stop_app_shell()
{
    CHECK(g_shell);
    delete g_shell;
    g_shell = nullptr;
    app::quit();
}
