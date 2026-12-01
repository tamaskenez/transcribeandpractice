import AppKit
import TheApp

// Posts a message (or any work) asynchronously to the main queue, so the App is never re-entered from a UI callback.
// DispatchQueue, not Task: it keeps FIFO order. Usage: post { app.handle(sid, appmsg.FileOpenCommand()) }
// Work posted after the App has quit is dropped.
@MainActor
func post(_ work: @escaping @MainActor () -> Void) {
    DispatchQueue.main.async {
        if AppController.shared.isAppRunning { work() }
    }
}

// The app-level UI: implements the `UI` callbacks and owns the windows. The App (C++) decides when windows open and
// close; this class only carries out its commands and reports back what the user did.
@MainActor
final class AppController {
    static let shared = AppController()

    private(set) var isAppRunning = false
    private var welcomeWindow: WelcomeWindowController?
    // A controller stays here until the App has processed its WindowClosed message: the App holds its SessionUI (an
    // unretained pointer to the controller) until then.
    private var sessionWindows: [app.SessionId: SessionWindowController] = [:]

    private init() {}

    func start() {
        var ui = UI()
        ui.quit_application = { _ in
            // Deferred: terminate() exits the process from inside the call, while the App is still in handle().
            DispatchQueue.main.async { NSApp.terminate(nil) }
        }
        ui.show_modal_dialog = { _, md in
            MainActor.assumeIsolated { AppController.shared.showModalDialog(md) }
        }
        ui.show_alert = { _, title, message in
            let t = String(cString: title!)
            let m = String(cString: message!)
            MainActor.assumeIsolated { AppController.shared.showAlert(title: t, message: m) }
        }
        ui.open_welcome_window = { _ in
            MainActor.assumeIsolated { AppController.shared.openWelcomeWindow() }
        }
        ui.close_welcome_window = { _ in
            MainActor.assumeIsolated { AppController.shared.welcomeWindow?.close() }
        }
        ui.open_new_session_window = { _, sid, _ in
            MainActor.assumeIsolated { AppController.shared.openSessionWindow(sid) }
        }
        isAppRunning = true
        app.initialize(ui)
    }

    func quit() {
        guard isAppRunning else { return }
        isAppRunning = false
        app.quit()
    }

    // The session id the menu commands apply to: the key window's (or, while it shows a sheet, its parent's), else
    // the welcome window's.
    var targetSessionId: app.SessionId? {
        var window = NSApp.keyWindow ?? NSApp.mainWindow
        while let parent = window?.sheetParent { window = parent }
        if let window {
            if window === welcomeWindow?.window { return app.k_welcome_window_session_id }
            if let sid = sessionWindows.first(where: { $0.value.window === window })?.key { return sid }
        }
        return welcomeWindow != nil ? app.k_welcome_window_session_id : nil
    }

    private func openWelcomeWindow() {
        guard welcomeWindow == nil else {
            welcomeWindow?.window.makeKeyAndOrderFront(nil)
            return
        }
        welcomeWindow = WelcomeWindowController(onClosed: { [weak self] in
            self?.welcomeWindow = nil
            post { app.handle(app.k_welcome_window_session_id, appmsg.WindowClosed()) }
        })
        post { app.handle(appmsg.WelcomeWindowOpened()) }
    }

    private func openSessionWindow(_ sid: app.SessionId) {
        guard let data = Optional(fromCxx: appstate.get_audio_file_data(sid)) else {
            assertionFailure("open_new_session_window for unknown session \(sid)")
            return
        }
        let controller = SessionWindowController(
            sid: sid, data: data, cascadeFrom: sessionWindows.max(by: { $0.key < $1.key })?.value.window,
            onClosed: { [weak self] in
                post {
                    app.handle(sid, appmsg.WindowClosed())
                    self?.sessionWindows[sid] = nil
                }
            })
        sessionWindows[sid] = controller
        post { app.handle(sid, appmsg.SessionWindowOpened(sui: controller.sessionUI())) }
    }

    private func showModalDialog(_ md: ui.ModalDialog) {
        switch md {
        case .open_audio_file:
            showOpenAudioFilePanel(over: welcomeWindow?.window, sid: app.k_welcome_window_session_id)
        @unknown default:
            assertionFailure("Unknown modal dialog")
        }
    }

    private func showAlert(title: String, message: String) {
        let alert = makeAlert(title: title, message: message)
        if let window = welcomeWindow?.window {
            alert.beginSheetModal(for: window)
        } else {
            // Deferred: runModal() runs a nested event loop, which must not happen inside an App callback.
            DispatchQueue.main.async { _ = alert.runModal() }
        }
    }
}

// Shared by the welcome and the session windows.

@MainActor
func makeAlert(title: String, message: String) -> NSAlert {
    let alert = NSAlert()
    alert.alertStyle = .warning
    alert.messageText = title
    alert.informativeText = message
    return alert
}

// Shows the open panel as a sheet over `window` (free-standing if nil). The chosen file is posted as
// UserPickedFileToOpen from `sid`.
@MainActor
func showOpenAudioFilePanel(over window: NSWindow?, sid: app.SessionId) {
    // A second File > Open while the panel is up is ignored.
    if window?.attachedSheet != nil { return }
    let panel = NSOpenPanel()
    panel.allowedContentTypes = [.audio]
    panel.canChooseFiles = true
    panel.canChooseDirectories = false
    panel.allowsMultipleSelection = false
    let completion: (NSApplication.ModalResponse) -> Void = { response in
        guard response == .OK, let url = panel.url else { return }
        MainActor.assumeIsolated { postOpenFile(url, from: sid) }
    }
    if let window {
        panel.beginSheetModal(for: window, completionHandler: completion)
    } else {
        panel.begin(completionHandler: completion)
    }
}

@MainActor
func postOpenFile(_ url: URL, from sid: app.SessionId) {
    let path = url.path(percentEncoded: false)
    post { app.handle(sid, appmsg.UserPickedFileToOpen(path: std.string(path))) }
}
