import AppKit
import SwiftUI
import TheApp

// The windows are AppKit windows hosting SwiftUI views, created by AppController when the App (C++) asks for them, so
// the App decides about every window, including the first one. The SwiftUI scene here only provides the menus;
// Settings is the one scene type that doesn't open a window at launch.
@main
struct TheAppMain: App {
    @NSApplicationDelegateAdaptor private var delegate: AppDelegate

    var body: some Scene {
        Settings { EmptyView() }
            .commands {
                CommandGroup(replacing: .appSettings) {}
                CommandGroup(replacing: .newItem) {
                    Button(AppConstants.menuFileOpen) {
                        guard let sid = AppController.shared.targetSessionId else { return }
                        post { app.handle(sid, appmsg.FileOpenCommand()) }
                    }
                    .keyboardShortcut("o")
                }
            }
    }
}

final class AppDelegate: NSObject, NSApplicationDelegate {
    func applicationDidFinishLaunching(_ notification: Notification) {
        MainActor.assumeIsolated { AppController.shared.start() }
    }

    // The App decides when to quit (UI.quit_application).
    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool {
        false
    }

    // Runs on the main thread after the last event was handled. Messages still queued afterwards are never processed,
    // the process exits when this returns.
    func applicationWillTerminate(_ notification: Notification) {
        MainActor.assumeIsolated { AppController.shared.quit() }
    }
}
