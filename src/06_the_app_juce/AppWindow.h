#pragma once

#include "../04_the_app/app_interface/SessionId.h"
#include "../04_the_app/app_interface/UI.h"
#include "AlertQueue.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>

// Provides what the windows need from the shell.
struct WindowContext {
    juce::MenuBarModel& menu_bar_model;
    juce::KeyListener& key_mappings;
};

// Common base of the welcome and the session windows.
class AppWindow : public juce::DocumentWindow
{
public:
    // `on_closed` is called once, when the window has been closed. It must not destroy the window right away.
    AppWindow(
      app::SessionId sid,
      const juce::String& title,
      int required_buttons,
      const WindowContext& context,
      std::function<void()> on_closed
    );
    ~AppWindow() override;

    app::SessionId session_id() const
    {
        return sid;
    }
    bool is_closed() const
    {
        return closed;
    }

    // Idempotent. Hides the window and calls on_closed, the owner destroys the window later.
    void close();

    void show_modal_dialog(ui::ModalDialog md);
    void show_alert(const juce::String& title, const juce::String& message);

private:
    void show_open_audio_file_dialog();

    const app::SessionId sid;
    const WindowContext context;
    const std::function<void()> on_closed;
    bool closed = false;
    AlertQueue alerts{this};
    std::unique_ptr<juce::FileChooser> file_chooser; // Not null while the dialog is open.
};

// Base of the windows' content: files dropped anywhere on it are opened.
class FileDropContent
    : public juce::Component
    , public juce::FileDragAndDropTarget
{
public:
    explicit FileDropContent(app::SessionId sid);

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void fileDragEnter(const juce::StringArray& files, int x, int y) override;
    void fileDragExit(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

protected:
    const app::SessionId sid;
    bool is_drop_targeted = false; // Changes are followed by a repaint().

private:
    void set_drop_targeted(bool b);
};
