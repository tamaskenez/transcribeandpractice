#pragma once

#include <memory>

#include "msg.h"

struct AppState;
class UI;

class App
{
public:
    virtual void set_ui(UI*) = 0;
    virtual ~App() = default;
};

#if !defined(__swift__)
class AppForCpp : public App
{
public:
    [[nodiscard]] virtual const AppState& app_state() const = 0;

    virtual void receive(const msg::V& x) = 0;
};

std::unique_ptr<App> make_app(bool set_as_global);

std::unique_ptr<AppForCpp> make_app_for_cpp(bool set_as_global);
#endif

void forget_global_app();
