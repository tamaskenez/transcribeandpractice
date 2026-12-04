#pragma once

#include "../04_the_app/app_interface/App.h"
#include "../04_the_app/app_interface/UI.h"
#include "../04_the_app/app_interface/appmsg.h"
#include "AlertQueue.h"
#include "AppConstants.h"
#include "SessionWindow.h"
#include "WelcomeWindow.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <map>
#include <memory>
#include <utility>

// The app-level UI: implements the `UI` callbacks, the menus, and owns the windows. The App decides when windows open
// and close; this class only carries out its commands and reports back what the user did.
// Exists while the App is running: the constructor initializes the App, the destructor quits it.
class AppController final
    : public juce::ApplicationCommandTarget
    , private juce::MenuBarModel
{
public:
    AppController();
    ~AppController() override;

    static bool is_app_running();

    ApplicationCommandTarget* getNextCommandTarget() override;
    void getAllCommands(juce::Array<juce::CommandID>& commands) override;
    void getCommandInfo(juce::CommandID id, juce::ApplicationCommandInfo& info) override;
    bool perform(const InvocationInfo& info) override;

private:
    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex(int index, const juce::String& name) override;
    void menuItemSelected(int, int) override {}

    UI make_ui();
    void show_modal_dialog(ui::ModalDialog md);
    void show_alert(const juce::String& title, const juce::String& message);
    void open_welcome_window();
    void close_welcome_window();
    void open_session_window(app::SessionId sid);
    void show_about();

    WindowContext window_context();
    // The window the menu commands apply to: the active one, else the welcome window. Null if there's none.
    AppWindow* target_window();

    juce::ApplicationCommandManager commands;
    juce::PopupMenu mac_app_menu_items;
    // Alerts which don't belong to a window.
    AlertQueue alerts{nullptr};
    // A window, though hidden, stays here until the App has processed its WindowClosed message: the App holds its
    // SessionUI (a pointer to the window) until then.
    std::unique_ptr<WelcomeWindow> welcome_window;
    std::map<app::SessionId, std::unique_ptr<SessionWindow>> session_windows;
};

// Posts a message (or any work) asynchronously to the message thread, so the App is never re-entered from a UI
// callback. Usage: post([sid] { app::handle(sid, appmsg::FileOpenCommand{}); });
// Work posted after the App has quit is dropped.
template<class F>
void post(F work)
{
    juce::MessageManager::callAsync([w = std::move(work)] {
        if (AppController::is_app_running()) {
            w();
        }
    });
}
