# Architecture

The music transcription & practice app is a desktop app for macOS, Windows and Linux. It has a C++ core and native UI
layers. The core owns the state and the logic. A UI layer only displays the state and forwards user input.

- The primary UI is SwiftUI on macOS. Development happens there first.
- A JUCE UI follows after major milestones, to cover Windows and Linux (and it runs on macOS too).

The architecture was validated by a toy app (labels x, y, sum, a Mirror button, a draggable circle) implemented with
both UIs. Use it as the reference implementation:

- `src/01_archpoc`: the C++ core (AppState, App) and its tests.
- `src/02_archpoc_swiftui`: the SwiftUI frontend.
- `src/03_archpoc_juce`: the JUCE frontend.

## Modules

| Module | Language | Role |
|---|---|---|
| AppState | C++ | All application state, as a graph of reactive nodes. |
| App | C++ | Single entry point of all messages, all application logic, the only writer of AppState. |
| UI | C++ interface (`struct UI`), implemented in Swift or C++ | Displays AppState, sends user input to the App as messages, executes the App's commands. |
| Shell | platform specific | The executable's entry point (`ArchPocApp.swift`, `Main.cpp`): initializes the App, creates the UI, connects them, provides platform services (e.g. posting messages), shuts down. |

Roughly model-view-controller: AppState is the model, the UI is the view, the App is the controller. The App drives
the UI: it decides what is shown at a high level, the UI decides how.

Everything runs on the main (message) thread: the App, the AppState and the UI callbacks. (Background work, e.g. audio,
is not designed yet.)

Sections marked *(planned)* describe the intended approach for something the archpoc doesn't exercise yet.
For the Swift/C++ interop details (copying, ownership, what Swift can't import) see `swift_cpp_interop.md`.

## The C++ interface

The interface between the core and the UIs is four headers, written so that Swift can import them (see the SwiftUI
section):

- `appmsg.h`: the upstream messages, plain structs in `namespace appmsg`, e.g. `appmsg::SetXY{int x, y}`,
  `appmsg::Mirror{}`.
- `App.h`: `namespace app` with `initialize()`, `set_ui(UI)`, `quit()` and one `handle(appmsg::X)` overload per
  message.
- `UI.h`: `struct UI`, the UI as seen by the App. Plain C function pointers so another language can provide them
  directly, plus a `void* ctx` passed back as their first argument. Each pointer defaults to a no-op function, so the
  App calls them without null checks and a UI only sets the ones it handles.
- `AppState.h`: `namespace appstate` with constants and one read function per field (`appstate::x()`). The `AppState`
  struct itself is in the same file, inside `#if !defined(__swift__)`.

Messages are dispatched by overload resolution: sending a message the App doesn't accept is a compile error, and no
`std::variant`/`std::any` is needed (Swift couldn't use those anyway).

There's one global App instance (`app::initialize()` creates it, `app::quit()` destroys it). Its implementation,
`AppImpl` in `App.cpp`, holds the AppState, the current `UI`, and transient interaction state that isn't part of
AppState (e.g. the grab offset of an ongoing drag). All access goes through `the_app()`, which `DCHECK`s that the App
is initialized.

## Shared strings and constants

The app's strings and constants (app name, bundle id, version, UI texts, window sizes) are defined once, in
`src/app_constants.json`, a flat object of snake_case keys with string, number or boolean values.
`src/app_constants.cmake` reads it at configure time (editing the JSON re-runs CMake) and makes it available to each
language:

- CMake: `APPCONST_<key>`, and `APPCONST_<key>_XML` escaped for XML, e.g. for `Info.plist.in` or `juce_add_gui_app`.
- C++: the generated `AppConstants.h`, `appconst::<key>` (`std::string_view`, `int`, `double`, `bool`), on `the_app`'s
  include path.
- Swift: the generated `AppConstants.swift`, `AppConstants.<camelCaseKey>`, compiled into the Swift target.

Platform-specific parts stay in the UI, e.g. the shortcut in the hint: `"\(AppConstants.openAudioFileHint) (⌘O)"`.

## Upstream: UI → App messages

- The UI turns user input into `appmsg` messages and posts them asynchronously to the main thread:
  `DispatchQueue.main.async { app.handle(m) }` in Swift, `juce::MessageManager::callAsync` in JUCE. So the App is never
  re-entered from a UI callback. In Swift use `DispatchQueue.main.async`, not `Task { @MainActor in }`: tasks can be
  reordered by priority, the dispatch queue keeps FIFO order.
- Messages carry raw input in model terms, the logic is in the App. E.g. dragging sends `DragBegin/DragMove/DragEnd`
  with pointer positions in canvas coordinates; the App keeps the grab offset, clamps to the canvas and applies the
  validation rules. Don't put application logic in a UI layer, it would have to be written twice.
- The UI must make sure paired messages stay paired, e.g. a cancelled gesture must still send `DragEnd` (SwiftUI:
  `@GestureState`, which is reset on cancel, and `onChange` of it; `onEnded` isn't called on cancel).

### Messages from the App to itself *(planned)*

The App needs to send messages to itself: timer ticks (e.g. playback position), follow-up steps, and results of
background work (e.g. a file loaded on another thread). They must go through the same FIFO main queue as the UI's
messages, so that all messages are processed in order, and through the public `app::handle` like any other message.

- Posting is platform specific (libdispatch's `dispatch_async_f` / `dispatch_after_f` on macOS,
  `juce::MessageManager::callAsync` / `juce::Timer` in JUCE), so the shell provides it to the App, e.g. as
  `post(ctx, fn, arg)` and `post_after(ctx, delay, fn, arg)` function pointers, next to or in `struct UI`.
- A delayed message can arrive after `app::quit()`. Self-posted messages must be ignored when the App no longer exists
  (instead of hitting the `DCHECK` in `the_app()`), and a timer that's no longer needed must be ignored when it fires
  (e.g. keep a pending flag or a generation counter in the App).

## Downstream: App → UI calls

Two kinds of `UI` function pointers:

- **Commands**, e.g. `display_alert(ctx, message)`, later `show_open_audio_file_dialog`. The App calls them at the end
  of processing a message, after the state has been updated, so they may read the state.
- **Change notifications**, one per displayed field: `x_changed(ctx)` etc. See below.

An example flow, File → Open (not exercised in the archpoc yet):

- the UI posts `appmsg::FileOpenCommand`
- the App calls `UI::show_open_audio_file_dialog`
- the UI posts `appmsg::OpenAudioFile`
- the App updates AppState, and the UI gets change notifications for the affected fields.

## AppState and change notifications

AppState is built of meadow's ReactiveStateEngine (`_submodules/meadow`, `meadow/rse/ReactiveStateEngine.h`):

- `rse::Value<T>`: primary state, set by the App.
- `rse::Computed<T>`: derived state, with an updater function (`sum = x + y`). Computed lazily, on read, and only if an
  input changed. The engine tracks the dependencies.
- Undo/redo is not supported yet, it will be added while developing the actual app.

The UI is notified through the nodes' out-of-date observers (`register_out_of_date_observer`), which the App connects
to the `UI` notification pointers. Their semantics, which every UI must follow:

- **"Out of date", not "different"**: an input of the field changed, the value may be the same (Mirror with x == y
  still notifies sum).
- **Once until read**: after a notification, the next one comes only after the field has been read through
  `appstate::x()` etc. Nodes start out of date, so a UI must read every field it displays once at startup to receive
  notifications at all. A UI that displays a field reads it anyway. If several components display the same field, the
  notification must reach all of them, since whichever reads first re-arms it.
- **Mid-message**: notifications are called while the message is being processed, the state may be half updated. The
  callback must not read (or write) the state, only record that the field has to be re-read. Debug builds enforce
  this (`DCHECK(!in_out_of_date_observer)` in the engine).

Out-of-date observers exist only on `Computed` nodes. For a `Value` field, the App registers a version node
(`rse::Computed<rse::Timestamp> x_version`, `register_version(x)`) and observes that; `appstate::x()` reads the version
node too, to re-arm it.

Adding a displayed field:

1. Add the node to `struct AppState` (and its version node if it's a `Value`).
2. In `AppImpl`'s constructor: register the updater (for a `Computed`), the version node, and the out-of-date observer
   calling `ui.<field>_changed`.
3. Add `<field>_changed` to `struct UI`, defaulting to a no-op (`= [](void*) {};`).
4. Add `appstate::<field>()` to `AppState.h` / `App.cpp`, reading the version node and returning the value.
5. Implement the notification in each UI.

### Large data *(planned)*

The archpoc only has ints. For large data (audio, waveforms, note lists), read functions must not copy:

- Return `std::span<const T>` into the node's storage. Swift sees it as a `RandomAccessCollection` (`count`, `map`,
  `ForEach`) without copying the container; reading an element copies only that element.
- A span is valid only until the next message is processed, which may reallocate the storage. Use it within one
  `body` / `paint()` evaluation, never store it.
- Don't return `std::vector` by value (Swift copies the whole vector) or `const T&` (unavailable in Swift).
- For elements that are expensive to copy (strings, nested containers), provide per-element accessors (`name_at(i)`).

Decided against for now, revisit when a real use case needs it:

- Notifications only on real changes: they would require computing the node eagerly (losing laziness and coalescing
  of fast message sequences, e.g. drag moves). The preferred direction is to keep notifications lazy and let a
  consumer skip unchanged values at read time by comparing timestamps (expose `appstate::x_version()`).
- Notifications after the message, with reading allowed in the callback (needed for listener-style consumers, e.g.
  `juce::ListenerList`, `juce::Value`).

## SwiftUI frontend

Interop (`src/02_archpoc_swiftui/CMakeLists.txt`, `module.modulemap`):

- `module.modulemap` exposes the four headers as `import ArchPoc`. Swift sees C++ namespaces as enums
  (`app.handle(...)`, `appstate.x()`, `appmsg.SetXY(x:y:)`), `int` as `Int32`.
- Anything Swift can't or shouldn't import (meadow, the `AppState` struct, C++-only API) is guarded with
  `#if !defined(__swift__)`. Keep the shared headers free of heavy C++ otherwise.
- Swift 6, `-cxx-interoperability-mode=default`, `-parse-as-library` (`@main` entry point), `-Xcc -std=c++NN` matching
  the C++ standard. The C++ library is linked with `$<LINK_ONLY:archpoc_app>`, because its compile flags aren't meant
  for swiftc. Swift targets don't get the C++ warning flags (they're added for `COMPILE_LANGUAGE:CXX` only).

`AppModel` (`Sources/AppModel.swift`) is the bridge, a `@MainActor` singleton:

- A hand-written `Observable` conformance with an `ObservationRegistrar` (not the `@Observable` macro), because the
  values live in C++. A getter calls `registrar.access(self, keyPath:)` and returns `Int(appstate.x())`, so it keeps no
  copy of the state.
- A notification callback calls `registrar.withMutation(of: self, keyPath: \.x) {}`: it only invalidates the views that
  read `x`, which re-read it when SwiftUI re-evaluates them. This follows the notification rules naturally.
- The callbacks are non-capturing closures (C function pointers), so they reach the model through `AppModel.shared`
  inside `MainActor.assumeIsolated`; `ctx` is unused.
- Swift-only UI state (e.g. the alert being shown) is stored in the model normally, with `access`/`withMutation`.

Views read the model through `@Environment(AppModel.self)`.

Sending messages: the archpoc has a `send...` method on `AppModel` per message. For the actual app, use a generic
helper instead, called directly in views, so that adding a message costs one C++ struct and one `handle` overload and
nothing in Swift (a generic `send(message)` can't work, Swift can't resolve a C++ overload for a generic type):

```swift
@MainActor
func post(_ work: @escaping @MainActor () -> Void) {
    DispatchQueue.main.async(execute: work)
}

Button("Mirror") { post { app.handle(appmsg.Mirror()) } }
```

Controls with a value (Stepper, Slider, TextField, Toggle) bind to the state with a `Binding` that reads the state and
posts a message on change *(planned)*:

```swift
Binding(
    get: { model.tempo },
    set: { v in post { app.handle(appmsg.SetTempo(bpm: Int32(v))) } }
)
```

Shutdown *(planned, the archpoc's Swift app never calls `app::quit()`)*: an `NSApplicationDelegate` adopted with
`@NSApplicationDelegateAdaptor` calls `app::set_ui(UI())` and `app::quit()` in `applicationWillTerminate`, inside
`MainActor.assumeIsolated`.

Views that need heavy custom rendering (e.g. a waveform or spectrogram, with Metal) can be AppKit views hosted with
`NSViewRepresentable`, reading the same state.

## JUCE frontend

CMake (top-level `CMakeLists.txt`):

- JUCE is the `_submodules/JUCE` submodule, pinned to a release tag, added with
  `add_subdirectory(_submodules/JUCE SYSTEM EXCLUDE_FROM_ALL)` before `compiler_warnings.cmake`, so neither JUCE's
  targets nor its headers get our strict warnings. The project needs `LANGUAGES C CXX`.
- JUCE module sources are compiled inside our targets; `suppress_juce_source_warnings.cmake` disables warnings on them
  (`-w`), deferred until all targets are configured.
- Warnings that JUCE macros produce in our code are suppressed locally with `JUCE_BEGIN_IGNORE_WARNINGS_GCC_LIKE`
  (e.g. around `START_JUCE_APPLICATION`).
- `juce_add_gui_app` with `VERSION`, `JUCE_WEB_BROWSER=0`, `JUCE_USE_CURL=0`, linking `juce::juce_gui_basics` (more
  modules as needed) and the `juce_recommended_*` flags.
- Linux needs the dev packages listed in the CI workflow (freetype, fontconfig, X11), for juceaide at configure time
  and for the app.

Structure (`src/03_archpoc_juce`):

- `Main.cpp` is the shell: `initialise()` calls `app::initialize()` and creates the window; `shutdown()` destroys the
  window, then calls `app::quit()`. `shutdown()` runs after the message loop has stopped, so no queued message reaches
  the App after quit.
- The main component calls `app::set_ui` in its constructor with `ctx = this`. The callbacks are non-capturing lambdas
  inside a member function, so they can access private members. The destructor calls `app::set_ui(UI{})` and cancels
  pending async updates.

Turning notifications into screen updates is decided per component. Both ways are in `MainComponent`:

- **repaint, read in paint()** (the x label): the callback calls `repaint()`, `paint()` reads `appstate::x()`. No copy
  of the state, coalesced by JUCE's repaint. Best for custom-drawn components.
- **AsyncUpdater** (the y and sum labels, the circle): the callback sets an out-of-date flag per consumer and calls
  `triggerAsyncUpdate()`; `handleAsyncUpdate()` reads the flagged fields and pushes them into stock components
  (`juce::Label::setText`, `setCentrePosition`). Needed for stock widgets, which hold their own copy.

The first update after `set_ui` must be done directly (all flags start set), to read every field and arm the
notifications.

Note that a JUCE modal window (e.g. `AlertWindow::showAsync`) blocks mouse input to the main window, so an alert raised
during a drag stops the drag.

## Testing

- The core is tested with gtest (`archpoc_test.cpp`) against the C API, through a recording `UI` whose callbacks log
  into a struct passed as `ctx`.
- A `render()` helper reads every field, like a UI displaying them; tests call it to arm the notifications before
  checking them.
- Invariants of the notification contract have tests, including a death test (debug builds only) that reading the
  state in a notification is rejected.
- The UI layers are thin wiring and have no automated tests; verify them by running the app.
- CI (`.github/workflows/ci.yml`) builds the core, its tests and the JUCE app on macOS, Windows and Linux.
