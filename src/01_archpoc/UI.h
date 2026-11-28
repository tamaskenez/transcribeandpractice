#pragma once

class UI
{
public:
    virtual void display_alert(const char* s) = 0;

    virtual ~UI() = default;
};
