import AppKit
import SwiftUI
import TheApp

@main
struct TheAppMain: App {
    @NSApplicationDelegateAdaptor private var delegate: AppDelegate

    var body: some Scene {
        Window(AppConstants.appName, id: "main") {
            ContentView().environment(AppModel.shared)
        }
        .commands {
            CommandGroup(replacing: .newItem) {
                Button(AppConstants.menuFileOpen) { post { app.handle(appmsg.FileOpenCommand()) } }
                    .keyboardShortcut("o")
            }
        }
    }
}

final class AppDelegate: NSObject, NSApplicationDelegate {
    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool {
        true
    }

    // Runs on the main thread after the last event was handled. Messages still queued afterwards are never processed,
    // the process exits when this returns.
    func applicationWillTerminate(_ notification: Notification) {
        MainActor.assumeIsolated { AppModel.shared.quit() }
    }
}
