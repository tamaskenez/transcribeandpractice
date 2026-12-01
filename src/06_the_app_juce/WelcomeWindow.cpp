#include "WelcomeWindow.h"

#include "AppController.h"
#include "utility.h"

namespace
{
class WelcomeContent final : public FileDropContent
{
public:
    WelcomeContent()
        : FileDropContent(app::k_welcome_window_session_id)
    {
        title.setText(to_juce(appconst::app_name), juce::dontSendNotification);
        title.setFont(juce::FontOptions(28.0f));
        title.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(title);

        open_button.setButtonText(to_juce(appconst::menu_file_open));
        open_button.addShortcut(juce::KeyPress(juce::KeyPress::returnKey));
        open_button.onClick = [] {
            post([] {
                app::handle(app::k_welcome_window_session_id, appmsg::FileOpenCommand{});
            });
        };
        addAndMakeVisible(open_button);

        setSize(appconst::welcome_window_width, appconst::welcome_window_height);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(margin);
        title.setBounds(r.removeFromTop(36));
        r.removeFromTop(spacing);
        open_button.setBounds(r.removeFromTop(32).withSizeKeepingCentre(120, 32));
        r.removeFromTop(spacing);
        drop_area = r;
    }

    void paint(juce::Graphics& g) override
    {
        const auto text_colour = findColour(juce::Label::textColourId);
        juce::Path outline;
        outline.addRoundedRectangle(drop_area.toFloat().reduced(1.0f), 12.0f);
        constexpr float dashes[] = {8.0f, 6.0f};
        juce::PathStrokeType(2.0f).createDashedStroke(outline, outline, dashes, 2);
        g.setColour(is_drop_targeted ? findColour(juce::Slider::thumbColourId) : text_colour.withAlpha(0.3f));
        g.fillPath(outline);

        g.setColour(text_colour.withAlpha(0.6f));
        g.setFont(juce::FontOptions(15.0f));
        g.drawText(to_juce(appconst::drop_audio_file_hint), drop_area, juce::Justification::centred, true);
    }

private:
    static constexpr int margin = 24;
    static constexpr int spacing = 20;

    juce::Label title;
    juce::TextButton open_button;
    juce::Rectangle<int> drop_area;
};
} // namespace

WelcomeWindow::WelcomeWindow(const WindowContext& context_arg, std::function<void()> on_closed_arg)
    : AppWindow(
        app::k_welcome_window_session_id,
        to_juce(appconst::app_name),
        minimiseButton | closeButton,
        context_arg,
        std::move(on_closed_arg)
      )
{
    setResizable(false, false);
    setContentOwned(new WelcomeContent, true);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
}

void WelcomeWindow::closeButtonPressed()
{
    close();
}
