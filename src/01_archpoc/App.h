#pragma once

#include <memory>

#include "msg.h"

struct AppState;
class UI;

namespace app
{
bool initialize();
void set_ui(UI*);
void quit();

void handle(msg::SetXY x);
void handle(msg::Mirror);
void handle(msg::DragBegin);
void handle(msg::DragMove);
void handle(msg::DragEnd);

const AppState& state();
} // namespace app
