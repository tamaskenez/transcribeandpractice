#pragma once

class UI
{
public:
    virtual void display_alert(const char* s) = 0;

    // Called by the App after a message has been processed, once for each AppState field whose value changed.
    virtual void x_changed() = 0;
    virtual void y_changed() = 0;
    virtual void sum_changed() = 0;

    virtual ~UI() = default;
};
