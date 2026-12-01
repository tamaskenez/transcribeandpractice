#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <deque>

// Shows native alerts with an OK button, one after the other. Destroying the queue closes the visible alert and drops
// the rest. Never blocks, so it can be used in an App callback.
class AlertQueue final
{
public:
    // The alerts are shown over `parent` if it's not null. `parent` must outlive the queue.
    explicit AlertQueue(juce::Component* parent);

    void show(const juce::String& title, const juce::String& message, juce::MessageBoxIconType icon);
    void clear();

private:
    void show_next();

    juce::Component* const parent;
    std::deque<juce::MessageBoxOptions> waiting;
    bool showing = false;
    juce::ScopedMessageBox box;

    JUCE_DECLARE_WEAK_REFERENCEABLE(AlertQueue)
    JUCE_DECLARE_NON_COPYABLE(AlertQueue)
};
