import AppKit
import SwiftUI
import TheApp

// The small window shown when there's no session: Open… button and a drop area.
// It closes without asking, so closing it reports WindowClosed directly (no CloseCommand).
@MainActor
final class WelcomeWindowController: NSObject, NSWindowDelegate {
    let window: NSWindow
    private let onClosed: () -> Void

    init(onClosed: @escaping () -> Void) {
        self.onClosed = onClosed
        window = NSWindow(
            contentRect: NSRect(
                x: 0, y: 0,
                width: AppConstants.welcomeWindowWidth, height: AppConstants.welcomeWindowHeight),
            styleMask: [.titled, .closable, .miniaturizable],
            backing: .buffered, defer: false)
        super.init()
        window.isReleasedWhenClosed = false
        window.title = AppConstants.appName
        window.contentViewController = NSHostingController(rootView: WelcomeView())
        window.delegate = self
        window.center()
        window.makeKeyAndOrderFront(nil)
    }

    // Idempotent: the App may ask again before it learns that the window is closed.
    func close() {
        if window.isVisible { window.close() }
    }

    func windowWillClose(_ notification: Notification) {
        onClosed()
    }
}

struct WelcomeView: View {
    private let sid = app.k_welcome_window_session_id
    @State private var isDropTargeted = false

    var body: some View {
        VStack(spacing: 20) {
            Text(AppConstants.appName)
                .font(.largeTitle)
            Button(AppConstants.menuFileOpen) {
                post { app.handle(sid, appmsg.FileOpenCommand()) }
            }
            .controlSize(.large)
            .keyboardShortcut(.defaultAction)
            Text(AppConstants.dropAudioFileHint)
                .foregroundStyle(.secondary)
                .frame(maxWidth: .infinity, maxHeight: .infinity)
                .background {
                    RoundedRectangle(cornerRadius: 12)
                        .strokeBorder(style: StrokeStyle(lineWidth: 2, dash: [8, 6]))
                        .foregroundStyle(isDropTargeted ? Color.accentColor : Color.secondary.opacity(0.5))
                }
        }
        .padding(24)
        .frame(
            width: CGFloat(AppConstants.welcomeWindowWidth),
            height: CGFloat(AppConstants.welcomeWindowHeight)
        )
        .openAudioFilesOnDrop(from: sid, isTargeted: $isDropTargeted)
    }
}

extension View {
    // Dropped files are posted one by one as UserPickedFileToOpen; each opens in its own session window.
    func openAudioFilesOnDrop(from sid: app.SessionId, isTargeted: Binding<Bool>) -> some View {
        dropDestination(for: URL.self) { urls, _ in
            let files = urls.filter(\.isFileURL)
            for url in files { postOpenFile(url, from: sid) }
            return !files.isEmpty
        } isTargeted: { isTargeted.wrappedValue = $0 }
    }
}
