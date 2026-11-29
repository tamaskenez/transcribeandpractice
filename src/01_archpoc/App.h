#pragma once

#include "UI.h"
#include "appmsg.h"

struct AppState;

namespace app
{
bool initialize();
void set_ui(UI ui);
void quit();

void handle(appmsg::SetXY x);
void handle(appmsg::Mirror);
void handle(appmsg::DragBegin);
void handle(appmsg::DragMove);
void handle(appmsg::DragEnd);

const AppState& state();
} // namespace app
