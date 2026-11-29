#pragma once

#include "UI.h"
#include "appmsg.h"

#if !defined(__swift__)
struct AppState;
#endif

namespace app
{
// Must be called before any other function, and not again until quit().
void initialize();
void set_ui(UI ui);
void quit();

void handle(appmsg::SetXY x);
void handle(appmsg::Mirror);
void handle(appmsg::DragBegin);
void handle(appmsg::DragMove);
void handle(appmsg::DragEnd);

#if !defined(__swift__)
const AppState& state();
#endif
} // namespace app
