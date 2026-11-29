#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Displays the AppState and implements the App's UI, demonstrating two ways of turning the App's change notifications
// (UI::x_changed etc.) into screen updates. The notifications arrive while a message is being processed, so they can't
// read the state, only schedule the update:
//
// 1. x label: the notification calls repaint(), and paint() reads the state. There's no copy of the state, like in
//    the SwiftUI frontend.
// 2. Everything else (y and sum labels, circle): the notification marks what needs an update and triggers an
//    AsyncUpdater. handleAsyncUpdate() reads the state and pushes it into stock JUCE components (juce::Label, the
//    circle's bounds), which keep a copy of it.
//
// Either way, reading the field re-arms its notification. x is read by both the x label and the circle, and a
// notification is sent once until the field is read, so x_changed updates both: whichever reads x first re-arms it.
class MainComponent final
    : public juce::Component
    , private juce::AsyncUpdater
{
public:
    MainComponent();
    ~MainComponent() override;

    void resized() override;

private:
    // Option 1: draws "x: <value>", reading x in paint().
    class XLabel final : public juce::Component
    {
    public:
        void paint(juce::Graphics& g) override;
    };

    // canvas_size x canvas_size area with a circle at (x, y), origin at the top-left corner. Only forwards the pointer
    // positions to the App, which implements the dragging.
    class Canvas final : public juce::Component
    {
    public:
        Canvas();

        void set_circle_position(int x, int y);
        void paint(juce::Graphics& g) override;

    private:
        class Circle final : public juce::Component
        {
        public:
            void paint(juce::Graphics& g) override;
            bool hitTest(int x, int y) override;
            void mouseDown(const juce::MouseEvent& e) override;
            void mouseDrag(const juce::MouseEvent& e) override;
            void mouseUp(const juce::MouseEvent& e) override;
        };

        Circle circle;
    };

    void handleAsyncUpdate() override;

    XLabel x_label;
    juce::Label y_label, sum_label;
    juce::TextButton mirror_button{"Mirror"};
    Canvas canvas;

    // Option 2: what handleAsyncUpdate() has to update.
    bool y_label_out_of_date = true;
    bool sum_label_out_of_date = true;
    bool circle_out_of_date = true;
};
