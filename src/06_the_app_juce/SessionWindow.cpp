#include "SessionWindow.h"

#include "AppController.h"
#include "utility.h"

namespace
{
constexpr int k_cascade_offset = 24;

class SessionContent final : public FileDropContent
{
public:
    SessionContent(app::SessionId sid_arg, const appstate::AudioFileData& data)
        : FileDropContent(sid_arg)
    {
        add_label(filename, to_juce(data.filename), juce::Justification::centred);
        filename.setFont(juce::FontOptions(22.0f));
        add_label(sample_rate_label, to_juce(appconst::label_sample_rate), juce::Justification::centredLeft);
        add_label(sample_rate_value, juce::String(data.sample_rate) + " Hz", juce::Justification::centredLeft);
        add_label(length_label, to_juce(appconst::label_length), juce::Justification::centredLeft);
        add_label(length_value, juce::String(data.length_sec, 3) + " s", juce::Justification::centredLeft);
        for (auto* l : {&sample_rate_label, &length_label}) {
            l->setAlpha(0.6f);
        }
        setSize(appconst::session_window_width, appconst::session_window_height);
    }

    void resized() override
    {
        constexpr int filename_height = 32;
        constexpr int spacing = 12;
        constexpr int row_height = 24;
        constexpr int label_width = 100;
        constexpr int value_width = 120;
        auto r = getLocalBounds().reduced(16);
        r = r.withSizeKeepingCentre(r.getWidth(), filename_height + spacing + 2 * row_height);
        filename.setBounds(r.removeFromTop(filename_height));
        r.removeFromTop(spacing);
        r = r.withSizeKeepingCentre(label_width + value_width, r.getHeight());
        auto row = r.removeFromTop(row_height);
        sample_rate_label.setBounds(row.removeFromLeft(label_width));
        sample_rate_value.setBounds(row);
        row = r.removeFromTop(row_height);
        length_label.setBounds(row.removeFromLeft(label_width));
        length_value.setBounds(row);
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        if (is_drop_targeted) {
            g.setColour(findColour(juce::Slider::thumbColourId));
            g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(5.5f), 8.0f, 3.0f);
        }
    }

private:
    void add_label(juce::Label& label, const juce::String& text, juce::Justification justification)
    {
        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(justification);
        addAndMakeVisible(label);
    }

    juce::Label filename;
    juce::Label sample_rate_label, sample_rate_value;
    juce::Label length_label, length_value;
};

SessionWindow& session_window(void* ctx)
{
    return *static_cast<SessionWindow*>(ctx);
}
} // namespace

SessionWindow::SessionWindow(
  app::SessionId sid_arg,
  const appstate::AudioFileData& data,
  const juce::Component* cascade_from,
  const WindowContext& context_arg,
  std::function<void()> on_closed_arg
)
    : AppWindow(sid_arg, to_juce(data.filename), allButtons, context_arg, std::move(on_closed_arg))
{
    setResizable(true, false);
    setContentOwned(new SessionContent(sid_arg, data), true);
    const auto border = getContentComponentBorder(); // The menu bar.
    setResizeLimits(
      appconst::main_window_min_width + border.getLeftAndRight(),
      appconst::main_window_min_height + border.getTopAndBottom(),
      0x3fffffff,
      0x3fffffff
    );
    centreWithSize(getWidth(), getHeight());
    if (cascade_from) {
        const auto bounds =
          getBounds().withPosition(cascade_from->getPosition().translated(k_cascade_offset, k_cascade_offset));
        // Stays centered if it would hang off the screen.
        const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(bounds);
        if (display && display->userBounds.contains(bounds.toFloat())) {
            setBounds(bounds);
        }
    }
    setVisible(true);
}

SessionUI SessionWindow::session_ui()
{
    return SessionUI{
      .ctx = this,
      .close =
        [](void* ctx) {
            session_window(ctx).close();
        },
      .show_modal_dialog =
        [](void* ctx, ui::ModalDialog md) {
            session_window(ctx).show_modal_dialog(md);
        },
      .show_alert =
        [](void* ctx, const char* title, const char* message) {
            session_window(ctx).show_alert(juce::String::fromUTF8(title), juce::String::fromUTF8(message));
        },
    };
}

void SessionWindow::closeButtonPressed()
{
    post([id = session_id()] {
        app::handle(id, appmsg::CloseCommand{});
    });
}
