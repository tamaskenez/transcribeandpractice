#pragma once

#include "AppWindow.h"

// The small window shown when there's no session: Open… button and a drop area.
// It closes without asking, so closing it reports WindowClosed directly (no CloseCommand).
class WelcomeWindow final : public AppWindow
{
public:
    WelcomeWindow(const WindowContext& context, std::function<void()> on_closed);

    void closeButtonPressed() override;
};
