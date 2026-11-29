#pragma once

#include "appmsg.h"

struct AppState;
class UI;

namespace app
{
bool initialize();
void set_ui(UI*);
void quit();

void handle(appmsg::SetXY x);
void handle(appmsg::Mirror);
void handle(appmsg::DragBegin);
void handle(appmsg::DragMove);
void handle(appmsg::DragEnd);

const AppState& state();
} // namespace app
