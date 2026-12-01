# UI decisions

UI-side decisions additional to what milestone-01.md contains.
Can be used to implement the milestone for another UI backend.

The decisions below were made in the SwiftUI frontend (`src/05_the_app_swiftui`) and followed by the JUCE one
(`src/06_the_app_juce`), except where noted. All shared texts and sizes are in `src/app_constants.json`.

## Startup, quitting

- The UI opens no window on its own. It calls `app::initialize(ui)`, and the App asks for the welcome window.
- The UI doesn't quit when the last window closes, the App calls `UI::quit_application`. The UI must not exit the process
  or call `app::quit()` inside that call, the App is still in `handle()`.
- The Quit menu item (and a quit request from the OS) quits right away: no `CloseCommand`s, no `WindowClosed`s, only
  `app::quit()` after the last message. Messages posted after that are dropped.

## Messages and window lifetime

- All messages are posted, including `WelcomeWindowOpened` and `SessionWindowOpened`, which are sent right after the
  window has been created in `open_welcome_window` / `open_new_session_window`.
- The session window object, the `ctx` of its `SessionUI`, must exist until the App has processed `WindowClosed`. So
  `SessionUI::close` closes (hides) the window and posts `WindowClosed`; the object is destroyed after that message.
- Closing is idempotent: the App may ask for it again before it has processed `WindowClosed` (e.g. `CloseCommand` twice).
- Session window: the close button and File > Close only post `CloseCommand`. The window stays open until the App calls
  `SessionUI::close`.
- Welcome window: it closes without asking, only `WindowClosed` is sent, no `CloseCommand`.

## Windows

- Titles: the app name (welcome window), the filename (session window; from `appstate::get_audio_file_data`, the `title`
  argument of `open_new_session_window` is the full path and it's not used).
- The sizes in the constants are content sizes (without title bar and menu bar).
- Welcome window: fixed size, can be minimized, centered on the screen.
- Session window: resizable, minimum size is `main_window_min_*`. The first is centered, the others are placed 24 points
  right and down from the most recently opened session window which is still open. JUCE: centered if that would hang off
  the screen.
- Welcome window content, from top to bottom: the app name in large font, the Open… button (default button: Return
  presses it), and the drop hint in a dashed rounded rectangle filling the rest. Margin 24, spacing 20.
- Session window content, centered: the filename in large font, below it two rows, "Sample rate: N Hz" and
  "Length: N.NNN s" (3 decimals), with dimmed labels. The data doesn't change, it's read once, when the window opens.
  - SwiftUI formats the numbers with the user's locale (48,000 Hz) and the filename is selectable. JUCE: 48000 Hz with a
    decimal point, not selectable.
- SwiftUI follows the system's light/dark appearance, JUCE uses its default (dark) colors.

## Menus

- Application-name menu: About, Quit (Cmd/Ctrl+Q). File menu: Open… (Cmd/Ctrl+O), Close (Cmd/Ctrl+W).
  - macOS: in the system menu bar, with the usual additional items (Services, Hide...).
  - Windows, Linux: menu bar in each window, the application-name menu is the first.
- Open… and Close apply to the active window. If none of our windows is active, to the welcome window, if it's open,
  otherwise they do nothing.
- Close on the welcome window is the same as its close button.
- About shows the app name, version and build number. SwiftUI: the standard About panel, JUCE: a message box.

## Open dialog

- Single file, no directories.
- File filter: SwiftUI uses the system's "audio" type, JUCE the extensions of
  `mediaio::get_supported_audio_read_formats()`.
- It's a sheet over the window the command applied to; JUCE: a separate window which blocks the app's windows.
- Open… while that window's dialog is already open is ignored.
- On cancel nothing is sent.

## Drag and drop

- The whole window accepts files, not only the dashed rectangle of the welcome window.
- Any file is accepted, not filtered by type: the App reports what it can't open.
- Multiple files: one `UserPickedFileToOpen` per file, in order, each opens its own window.
- While files are dragged over: accent-colored dashed rectangle (welcome window), accent-colored rounded border along the
  window's edge (session window).

## Alerts

- Native warning alert with the title, the message and OK, over the window it belongs to (macOS: sheet).
- `UI::show_alert` can arrive when the welcome window has been closed already (several files were dropped on it, the first
  opened and a later one failed): show a free-standing alert. Showing an alert must not block inside the callback.
- Several alerts of a window are shown one after the other. Closing the window closes its alerts.
