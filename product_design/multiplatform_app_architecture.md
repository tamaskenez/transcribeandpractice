# Architecture

This is the architecture of music transcription & practice desktop app, intended for Win/Mac/Linux.

A C++ core application driving native UI layers as backends. This is not a typo, the UI is backend,
not frontend.

We're working along the lines of the model-view-controller idea. The model, view controller
correspond to AppState, UI, App.

The AppState and App is C++, the UI has a C++ interface, the rest is platform specific.
There's an additional component, AppShell, which is platform-specific and creates and connects
App and UI modules, communication, OS services.

The application state is stored in a centralized, reactive structure (AppState), which is a network
of primary and computed variables, which are updated on demand, with built-in undo/redo and snapshot
support.

The App module has the following responsibilities:

- single entry point of all messages (events), including UI messages that might change non-UI state
- application logic
- controls what needs to be shown on the UI, at a high level

The UI has direct, read-only view on application state. The specific ui implementation is hidden
behind a virtual interface. The app also has a virtual interface which is used by the shell, which
is the executable.

Downstream events are mostly synchronous function calls (app -> UI).
Upstream events (UI->app) are asynchronous messages.

An example flow of a user action, e.g. File -> Open:

- the UI posts `appmsg::FileOpenCommand`
- the App calls `UI::show_open_audio_file_dialog()`
- the UI posts `appmsg::OpenAudioFile`
- the App updates `AppState` and the UI gets notified, see below.

### Notifications of AppState changes

The AppState is built of reactive nodes (meadow's ReactiveStateEngine). The UI gets one notification per field it
displays (e.g. `UI::x_changed`) through the node's out-of-date observer:

- It means "out of date": an input of the field changed, the value itself may be the same.
- It's sent once, then again only after the UI has read the field. A UI that displays a field reads it anyway.
- It's sent while the message is being processed, so the UI must not read the state in the callback, only record that
  the field changed and read it later (e.g. SwiftUI's `ObservationRegistrar.withMutation`, which re-evaluates the
  views that use the field).
