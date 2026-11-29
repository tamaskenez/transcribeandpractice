#include "MainComponent.h"

#include "App.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace
{
class MainWindow final : public juce::DocumentWindow
{
public:
    explicit MainWindow(const juce::String& name)
        : DocumentWindow(
            name,
            juce::Desktop::getInstance().getDefaultLookAndFeel().findColour(ResizableWindow::backgroundColourId),
            allButtons
          )
    {
        setUsingNativeTitleBar(true);
        setContentOwned(new MainComponent, true);
        setResizable(false, false);
        centreWithSize(getWidth(), getHeight());
        setVisible(true);
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }
};

class ArchPocApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override
    {
        return JUCE_APPLICATION_NAME_STRING;
    }

    const juce::String getApplicationVersion() override
    {
        return JUCE_APPLICATION_VERSION_STRING;
    }

    bool moreThanOneInstanceAllowed() override
    {
        return true;
    }

    void initialise(const juce::String&) override
    {
        app::initialize();
        main_window = std::make_unique<MainWindow>(getApplicationName());
    }

    // Called after the message loop has stopped, so no queued upstream message reaches the App after quit().
    void shutdown() override
    {
        main_window.reset();
        app::quit();
    }

private:
    std::unique_ptr<MainWindow> main_window;
};
} // namespace

// The macro expands to a main() which casts char** to const char**.
JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE("-Wcast-qual")
START_JUCE_APPLICATION(ArchPocApplication)
JUCE_END_IGNORE_WARNINGS_GCC_LIKE
