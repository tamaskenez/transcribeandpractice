#include "AppController.h"

#include "../04_the_app/app_interface/appstate.h"
#include "utility.h"

namespace
{
AppController* g_controller = nullptr;

enum CommandIDs : juce::CommandID {
    k_file_open = 1,
    k_file_close,
    k_about
};

AppController& controller(void* ctx)
{
    return *static_cast<AppController*>(ctx);
}
} // namespace

AppController::AppController()
{
    jassert(!g_controller);
    g_controller = this;

    // All commands go to this object, which chooses the window they apply to.
    commands.setFirstCommandTarget(this);
    commands.registerAllCommandsForTarget(this);
    setApplicationCommandManagerToWatch(&commands);
#ifdef JUCE_MAC
    // JUCE adds the rest of the application menu, including Quit.
    mac_app_menu_items.addCommandItem(&commands, k_about);
    setMacMainMenu(this, &mac_app_menu_items);
#endif

    app::initialize(make_ui());
}

AppController::~AppController()
{
    welcome_window.reset();
    session_windows.clear();
#ifdef JUCE_MAC
    setMacMainMenu(nullptr);
#endif
    setApplicationCommandManagerToWatch(nullptr);
    g_controller = nullptr;
    app::quit();
}

bool AppController::is_app_running()
{
    return g_controller != nullptr;
}

juce::ApplicationCommandTarget* AppController::getNextCommandTarget()
{
    return nullptr;
}

void AppController::getAllCommands(juce::Array<juce::CommandID>& ids)
{
    for (const juce::CommandID id : {k_file_open, k_file_close, k_about}) {
        ids.add(id);
    }
    ids.add(juce::StandardApplicationCommandIDs::quit);
}

void AppController::getCommandInfo(juce::CommandID id, juce::ApplicationCommandInfo& info)
{
    const auto app_name = to_juce(appconst::app_name);
    const auto set = [&info](const juce::String& name) {
        info.setInfo(name, name, {}, 0);
    };
    switch (id) {
    case k_file_open:
        set(to_juce(appconst::menu_file_open));
        info.addDefaultKeypress('o', juce::ModifierKeys::commandModifier);
        break;
    case k_file_close:
        set(to_juce(appconst::menu_file_close));
        info.addDefaultKeypress('w', juce::ModifierKeys::commandModifier);
        break;
    case k_about:
        set(to_juce(appconst::menu_about) + " " + app_name);
        break;
    case juce::StandardApplicationCommandIDs::quit:
        set(to_juce(appconst::menu_quit) + " " + app_name);
        info.addDefaultKeypress('q', juce::ModifierKeys::commandModifier);
        break;
    default:
        break;
    }
}

bool AppController::perform(const InvocationInfo& info)
{
    switch (info.commandID) {
    case k_file_open:
        if (auto* w = target_window()) {
            post([sid = w->session_id()] {
                app::handle(sid, appmsg::FileOpenCommand{});
            });
        }
        return true;
    case k_file_close:
        if (auto* w = target_window()) {
            w->closeButtonPressed();
        }
        return true;
    case k_about:
        show_about();
        return true;
    case juce::StandardApplicationCommandIDs::quit:
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
        return true;
    default:
        return false;
    }
}

juce::StringArray AppController::getMenuBarNames()
{
#ifdef JUCE_MAC
    return {to_juce(appconst::menu_file)};
#else
    return {to_juce(appconst::app_name), to_juce(appconst::menu_file)};
#endif
}

juce::PopupMenu AppController::getMenuForIndex(int, const juce::String& name)
{
    juce::PopupMenu menu;
    if (name == to_juce(appconst::menu_file)) {
        menu.addCommandItem(&commands, k_file_open);
        menu.addSeparator();
        menu.addCommandItem(&commands, k_file_close);
    } else {
        menu.addCommandItem(&commands, k_about);
        menu.addSeparator();
        menu.addCommandItem(&commands, juce::StandardApplicationCommandIDs::quit);
    }
    return menu;
}

// The callbacks are lambdas in a member function, so they can access the private members.
UI AppController::make_ui()
{
    return UI{
      .ctx = this,
      .quit_application =
        [](void*) {
            // Only stops the message loop, the App is quit after that, in shutdown().
            juce::JUCEApplicationBase::quit();
        },
      .show_modal_dialog =
        [](void* ctx, ui::ModalDialog md) {
            controller(ctx).show_modal_dialog(md);
        },
      .show_alert =
        [](void* ctx, const char* title, const char* message) {
            controller(ctx).show_alert(juce::String::fromUTF8(title), juce::String::fromUTF8(message));
        },
      .open_welcome_window =
        [](void* ctx) {
            controller(ctx).open_welcome_window();
        },
      .close_welcome_window =
        [](void* ctx) {
            controller(ctx).close_welcome_window();
        },
      .open_new_session_window =
        [](void* ctx, app::SessionId sid, const char*) {
            controller(ctx).open_session_window(sid);
        },
    };
}

void AppController::show_modal_dialog(ui::ModalDialog md)
{
    if (welcome_window) {
        welcome_window->show_modal_dialog(md);
    }
}

void AppController::show_alert(const juce::String& title, const juce::String& message)
{
    // The welcome window may have gone already, e.g. several files were dropped on it and a later one can't be opened.
    if (welcome_window && !welcome_window->is_closed()) {
        welcome_window->show_alert(title, message);
    } else {
        alerts.show(title, message, juce::MessageBoxIconType::WarningIcon);
    }
}

void AppController::open_welcome_window()
{
    if (welcome_window && !welcome_window->is_closed()) {
        welcome_window->toFront(true);
        return;
    }
    welcome_window = std::make_unique<WelcomeWindow>(window_context(), [this] {
        post([this, window = welcome_window.get()] {
            app::handle(app::k_welcome_window_session_id, appmsg::WindowClosed{});
            if (welcome_window.get() == window) {
                welcome_window.reset();
            }
        });
    });
    post([] {
        app::handle(appmsg::WelcomeWindowOpened{});
    });
}

void AppController::close_welcome_window()
{
    if (welcome_window) {
        welcome_window->close();
    }
}

void AppController::open_session_window(app::SessionId sid)
{
    const auto data = appstate::get_audio_file_data(sid);
    if (!data) {
        jassertfalse;
        return;
    }
    // Next to the last opened window which is still open.
    const juce::Component* cascade_from = nullptr;
    for (const auto& [id, window] : session_windows) {
        if (!window->is_closed()) {
            cascade_from = window.get();
        }
    }
    auto window = std::make_unique<SessionWindow>(sid, *data, cascade_from, window_context(), [this, sid] {
        post([this, sid] {
            app::handle(sid, appmsg::WindowClosed{});
            session_windows.erase(sid);
        });
    });
    post([sid, sui = window->session_ui()] {
        app::handle(sid, appmsg::SessionWindowOpened{.sui = sui});
    });
    session_windows[sid] = std::move(window);
}

void AppController::show_about()
{
    alerts.show(
      to_juce(appconst::app_name),
      to_juce(appconst::label_version) + " " + to_juce(appconst::version) + " (" + juce::String(appconst::build_number)
        + ")",
      juce::MessageBoxIconType::InfoIcon
    );
}

WindowContext AppController::window_context()
{
    return WindowContext{.menu_bar_model = *this, .key_mappings = *commands.getKeyMappings()};
}

AppWindow* AppController::target_window()
{
    auto* active = dynamic_cast<AppWindow*>(juce::TopLevelWindow::getActiveTopLevelWindow());
    if (active && !active->is_closed()) {
        return active;
    }
    return welcome_window && !welcome_window->is_closed() ? welcome_window.get() : nullptr;
}
