#include "AlertQueue.h"

AlertQueue::AlertQueue(juce::Component* parent_arg)
    : parent(parent_arg)
{
}

void AlertQueue::show(const juce::String& title, const juce::String& message, juce::MessageBoxIconType icon)
{
    waiting.push_back(juce::MessageBoxOptions::makeOptionsOk(icon, title, message, {}, parent));
    if (!showing) {
        show_next();
    }
}

void AlertQueue::clear()
{
    waiting.clear();
    box = {};
    showing = false;
}

void AlertQueue::show_next()
{
    if (waiting.empty()) {
        return;
    }
    const auto options = waiting.front();
    waiting.pop_front();
    showing = true;
    box = juce::NativeMessageBox::showScopedAsync(options, [weak = juce::WeakReference<AlertQueue>(this)](int) {
        // Deferred: replacing `box` destroys the alert which is calling this.
        juce::MessageManager::callAsync([weak] {
            if (auto* self = weak.get(); self && self->showing) {
                self->showing = false;
                self->show_next();
            }
        });
    });
}
