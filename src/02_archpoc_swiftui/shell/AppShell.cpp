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
    unique_ptr<App> app;
    CallbackUI ui;
};

Shell* g_shell{};
} // namespace

void start_app_shell(UICallbacks callbacks)
{
    CHECK(!g_shell);
    g_shell = new Shell{.app = make_app(true), .ui = CallbackUI(callbacks)};
    g_shell->app->set_ui(&g_shell->ui);
}

void stop_app_shell()
{
    CHECK(g_shell);
    forget_global_app();
    delete g_shell;
    g_shell = nullptr;
}
