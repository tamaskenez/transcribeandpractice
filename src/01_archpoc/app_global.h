#pragma once

#include "msg.h"

struct AppState;

void send_to_app(msg::SetXY x);

void send_to_app(msg::Mirror);

const AppState& get_app_state();
