#pragma once

#include "../04_the_app/app_interface/appstate.h"
#include "AppWindow.h"

// One session's window. The App decides about closing: the close button and File > Close only post CloseCommand, and
// the window closes when the App calls SessionUI::close.
class SessionWindow final : public AppWindow
{
public:
    // The window is placed next to `cascade_from`, or centered if it's null.
    SessionWindow(
      app::SessionId sid,
      const appstate::AudioFileData& data,
      const juce::Component* cascade_from,
      const WindowContext& context,
      std::function<void()> on_closed
    );

    // Its ctx is this window, which must exist until the App has processed WindowClosed.
    SessionUI session_ui();

    void closeButtonPressed() override;
};
