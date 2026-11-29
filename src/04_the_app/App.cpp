#include "App.h"
#include "AppState.h"
#include "UI.h"

#include <meadow/cppext.h>

struct AppImpl {
    AppState as;
    UI ui{};

    AppImpl()
    {
        as.audio_file_path_version.register_version(as.audio_file_path);
        as.audio_file_path_version.register_out_of_date_observer([this] {
            if (ui.audio_file_path_changed) {
                ui.audio_file_path_changed(ui.ctx);
            }
        });
    }
};

namespace
{
unique_ptr<AppImpl> g;

// The global app, which must have been initialized.
AppImpl& the_app()
{
    DCHECK(g);
    return *g;
}
} // namespace

namespace app
{
void initialize()
{
    CHECK(!g);
    g = std::make_unique<AppImpl>();
}

void set_ui(UI ui)
{
    the_app().ui = ui;
}

void quit()
{
    DCHECK(g);
    g.reset();
}

void handle(appmsg::FileOpenCommand)
{
    auto& a = the_app();
    if (a.ui.show_open_audio_file_dialog) {
        a.ui.show_open_audio_file_dialog(a.ui.ctx);
    }
}

void handle(const appmsg::OpenAudioFile& msg)
{
    if (msg.path.empty()) {
        return;
    }
    the_app().as.audio_file_path.set(msg.path);
}

const AppState& state()
{
    return the_app().as;
}
} // namespace app

namespace appstate
{
const char* audio_file_path()
{
    auto& as = the_app().as;
    std::ignore = as.audio_file_path_version.get();
    return as.audio_file_path.get().c_str();
}
} // namespace appstate
