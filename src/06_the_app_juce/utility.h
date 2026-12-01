#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <string_view>

// All strings of the app are UTF-8.
inline juce::String to_juce(std::string_view sv)
{
    return juce::String::fromUTF8(sv.data(), static_cast<int>(sv.size()));
}
