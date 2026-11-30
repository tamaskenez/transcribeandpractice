#include "AppState.h"
#include "UI.h"

struct AppImpl {
    AppState as;
    UI ui{};

    AppImpl() {}
};
