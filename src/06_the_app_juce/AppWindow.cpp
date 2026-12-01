#include "AppWindow.h"

#include "AppController.h"
#include "mediaio.h"
#include "utility.h"

namespace
{
void post_open_file(const juce::String& path, app::SessionId sid)
{
    post([sid, p = path.toStdString()] {
        app::handle(sid, appmsg::UserPickedFileToOpen{.path = p});
    });
}

// E.g. "*.wav;*.mp3"
juce::String supported_audio_file_patterns()
{
    juce::StringArray patterns;
    for (const auto& f : mediaio::get_supported_audio_read_formats()) {
        for (const auto& e : f.extensions) {
            patterns.add("*" + to_juce(e));
        }
    }
    return patterns.joinIntoString(";");
}
} // namespace

AppWindow::AppWindow(
  app::SessionId sid_arg,
  const juce::String& title,
  int required_buttons,
  const WindowContext& context_arg,
  std::function<void()> on_closed_arg
)
    : DocumentWindow(
        title,
        juce::Desktop::getInstance().getDefaultLookAndFeel().findColour(ResizableWindow::backgroundColourId),
        required_buttons
      )
    , sid(sid_arg)
    , context(context_arg)
    , on_closed(std::move(on_closed_arg))
{
    setUsingNativeTitleBar(true);
    addKeyListener(&context.key_mappings);
#ifndef JUCE_MAC
    setMenuBar(&context.menu_bar_model);
#endif
}

AppWindow::~AppWindow()
{
    setMenuBar(nullptr);
    removeKeyListener(&context.key_mappings);
}

void AppWindow::close()
{
    if (closed) {
        return;
    }
    closed = true;
    file_chooser.reset();
    alerts.clear();
    setVisible(false);
    on_closed();
}

void AppWindow::show_modal_dialog(ui::ModalDialog md)
{
    if (closed) {
        return;
    }
    switch (md) {
    case ui::ModalDialog::open_audio_file:
        show_open_audio_file_dialog();
        break;
    }
}

void AppWindow::show_alert(const juce::String& title, const juce::String& message)
{
    if (!closed) {
        alerts.show(title, message, juce::MessageBoxIconType::WarningIcon);
    }
}

void AppWindow::show_open_audio_file_dialog()
{
    if (file_chooser) {
        return;
    }
    file_chooser = std::make_unique<juce::FileChooser>(
      to_juce(appconst::open_audio_file_hint), juce::File(), supported_audio_file_patterns(), true, false, this
    );
    file_chooser->launchAsync(
      juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
      [this](const juce::FileChooser& chooser) {
          const auto file = chooser.getResult(); // Doesn't exist (File()) on cancel.
          // Deferred: the chooser is calling this.
          juce::MessageManager::callAsync([safe = SafePointer<AppWindow>(this)] {
              if (safe) {
                  safe->file_chooser.reset();
              }
          });
          if (file != juce::File()) {
              post_open_file(file.getFullPathName(), sid);
          }
      }
    );
}

FileDropContent::FileDropContent(app::SessionId sid_arg)
    : sid(sid_arg)
{
}

bool FileDropContent::isInterestedInFileDrag(const juce::StringArray& files)
{
    return !files.isEmpty();
}

void FileDropContent::fileDragEnter(const juce::StringArray&, int, int)
{
    set_drop_targeted(true);
}

void FileDropContent::fileDragExit(const juce::StringArray&)
{
    set_drop_targeted(false);
}

void FileDropContent::filesDropped(const juce::StringArray& files, int, int)
{
    // fileDragExit may not be called after a drop.
    set_drop_targeted(false);
    for (const auto& f : files) {
        post_open_file(f, sid);
    }
}

void FileDropContent::set_drop_targeted(bool b)
{
    is_drop_targeted = b;
    repaint();
}
