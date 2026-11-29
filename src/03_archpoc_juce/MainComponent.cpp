#include "MainComponent.h"

#include "App.h"
#include "AppState.h"
#include "UI.h"

namespace
{
constexpr int margin = 16;
constexpr int spacing = 12;
constexpr int row_height = 24;
constexpr int label_width = 80;
constexpr int circle_radius = 10;

// Upstream messages are posted asynchronously to the message thread.
template<class Msg>
void post(Msg msg)
{
    juce::MessageManager::callAsync([msg] {
        app::handle(msg);
    });
}

MainComponent& main_component(void* ctx)
{
    return *static_cast<MainComponent*>(ctx);
}

juce::Point<int> canvas_position(const juce::MouseEvent& e)
{
    return e.getEventRelativeTo(e.eventComponent->getParentComponent()).getPosition();
}
} // namespace

MainComponent::MainComponent()
{
    addAndMakeVisible(x_label);
    addAndMakeVisible(y_label);
    addAndMakeVisible(sum_label);
    addAndMakeVisible(mirror_button);
    addAndMakeVisible(canvas);

    mirror_button.onClick = [] {
        post(appmsg::Mirror{});
    };

    // The callbacks are lambdas in a member function, so they can access the private members.
    app::set_ui(
      UI{
        .ctx = this,
        .display_alert =
          [](void*, const char* s) {
              juce::AlertWindow::showAsync(
                juce::MessageBoxOptions::makeOptionsOk(
                  juce::MessageBoxIconType::WarningIcon, "", juce::String::fromUTF8(s)
                ),
                std::function<void(int)>{}
              );
          },
        .x_changed =
          [](void* ctx) {
              auto& self = main_component(ctx);
              self.x_label.repaint();
              self.circle_out_of_date = true;
              self.triggerAsyncUpdate();
          },
        .y_changed =
          [](void* ctx) {
              auto& self = main_component(ctx);
              self.y_label_out_of_date = true;
              self.circle_out_of_date = true;
              self.triggerAsyncUpdate();
          },
        .sum_changed =
          [](void* ctx) {
              auto& self = main_component(ctx);
              self.sum_label_out_of_date = true;
              self.triggerAsyncUpdate();
          },
      }
    );

    // Everything starts out of date (see the flags' initial values), and the notifications are armed only by reading
    // the fields, so do the first update now.
    handleAsyncUpdate();

    setSize(2 * margin + appstate::canvas_size, 2 * margin + 2 * row_height + 2 * spacing + appstate::canvas_size);
}

MainComponent::~MainComponent()
{
    app::set_ui(UI{});
    cancelPendingUpdate();
}

void MainComponent::resized()
{
    auto r = getLocalBounds().reduced(margin);
    auto labels = r.removeFromTop(row_height);
    x_label.setBounds(labels.removeFromLeft(label_width));
    y_label.setBounds(labels.removeFromLeft(label_width));
    sum_label.setBounds(labels.removeFromLeft(label_width));
    r.removeFromTop(spacing);
    mirror_button.setBounds(r.removeFromTop(row_height).withWidth(label_width));
    r.removeFromTop(spacing);
    canvas.setTopLeftPosition(r.getTopLeft());
}

void MainComponent::handleAsyncUpdate()
{
    if (y_label_out_of_date) {
        y_label_out_of_date = false;
        y_label.setText("y: " + juce::String(appstate::y()), juce::dontSendNotification);
    }
    if (sum_label_out_of_date) {
        sum_label_out_of_date = false;
        sum_label.setText("sum: " + juce::String(appstate::sum()), juce::dontSendNotification);
    }
    if (circle_out_of_date) {
        circle_out_of_date = false;
        canvas.set_circle_position(appstate::x(), appstate::y());
    }
}

void MainComponent::XLabel::paint(juce::Graphics& g)
{
    // Like juce::Label's defaults, so it looks the same as the other labels.
    g.setColour(findColour(juce::Label::textColourId));
    g.setFont(juce::FontOptions(15.0f));
    g.drawText(
      "x: " + juce::String(appstate::x()), getLocalBounds().reduced(5, 1), juce::Justification::centredLeft, true
    );
}

MainComponent::Canvas::Canvas()
{
    addAndMakeVisible(circle);
    circle.setSize(2 * circle_radius, 2 * circle_radius);
    setSize(appstate::canvas_size, appstate::canvas_size);
}

void MainComponent::Canvas::set_circle_position(int x, int y)
{
    circle.setCentrePosition(x, y);
}

void MainComponent::Canvas::paint(juce::Graphics& g)
{
    g.fillAll(findColour(juce::ResizableWindow::backgroundColourId).darker(0.2f));
    g.setColour(findColour(juce::Label::outlineColourId).withAlpha(0.5f));
    g.drawRect(getLocalBounds());
}

void MainComponent::Canvas::Circle::paint(juce::Graphics& g)
{
    g.setColour(findColour(juce::Slider::thumbColourId));
    g.fillEllipse(getLocalBounds().toFloat());
}

bool MainComponent::Canvas::Circle::hitTest(int x, int y)
{
    return getLocalBounds().toFloat().getCentre().getDistanceFrom({static_cast<float>(x), static_cast<float>(y)})
        <= static_cast<float>(circle_radius);
}

void MainComponent::Canvas::Circle::mouseDown(const juce::MouseEvent& e)
{
    const auto p = canvas_position(e);
    post(appmsg::DragBegin{.x = p.x, .y = p.y});
}

void MainComponent::Canvas::Circle::mouseDrag(const juce::MouseEvent& e)
{
    const auto p = canvas_position(e);
    post(appmsg::DragMove{.x = p.x, .y = p.y});
}

void MainComponent::Canvas::Circle::mouseUp(const juce::MouseEvent&)
{
    post(appmsg::DragEnd{});
}
