#include "AppController.h"
#include "utility.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace
{
class TheApplication final : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override
    {
        return to_juce(appconst::app_name);
    }

    const juce::String getApplicationVersion() override
    {
        return to_juce(appconst::version);
    }

    bool moreThanOneInstanceAllowed() override
    {
        return true;
    }

    void initialise(const juce::String&) override
    {
        controller = std::make_unique<AppController>();
    }

    // Called after the message loop has stopped, so no queued upstream message reaches the App after it has quit.
    void shutdown() override
    {
        controller.reset();
    }

private:
    std::unique_ptr<AppController> controller;
};
} // namespace

// The macro expands to a main() which casts char** to const char**.
JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE("-Wcast-qual")
START_JUCE_APPLICATION(TheApplication)
JUCE_END_IGNORE_WARNINGS_GCC_LIKE
