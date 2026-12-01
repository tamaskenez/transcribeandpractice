import AppKit
import SwiftUI
import TheApp

// One session's window. The App decides about closing: the close button and File > Close (performClose) only post
// CloseCommand, and the window closes when the App calls SessionUI.close.
@MainActor
final class SessionWindowController: NSObject, NSWindowDelegate {
    let sid: app.SessionId
    let window: NSWindow
    private let onClosed: () -> Void

    init(sid: app.SessionId, data: appstate.AudioFileData, cascadeFrom: NSWindow?, onClosed: @escaping () -> Void) {
        self.sid = sid
        self.onClosed = onClosed
        window = NSWindow(
            contentRect: NSRect(
                x: 0, y: 0,
                width: AppConstants.sessionWindowWidth, height: AppConstants.sessionWindowHeight),
            styleMask: [.titled, .closable, .miniaturizable, .resizable],
            backing: .buffered, defer: false)
        super.init()
        window.isReleasedWhenClosed = false
        window.title = String(data.filename)
        window.contentMinSize = NSSize(
            width: AppConstants.mainWindowMinWidth, height: AppConstants.mainWindowMinHeight)
        window.contentViewController = NSHostingController(rootView: SessionView(sid: sid, data: data))
        window.delegate = self
        if let cascadeFrom {
            let offset: CGFloat = 24
            window.setFrameTopLeftPoint(
                NSPoint(x: cascadeFrom.frame.minX + offset, y: cascadeFrom.frame.maxY - offset))
        } else {
            window.center()
        }
        window.makeKeyAndOrderFront(nil)
    }

    // The callbacks get this controller as ctx, unretained. AppController keeps it alive while the App may call them.
    func sessionUI() -> SessionUI {
        var sui = SessionUI()
        sui.ctx = Unmanaged.passUnretained(self).toOpaque()
        sui.close = { ctx in
            MainActor.assumeIsolated { SessionWindowController.from(ctx).window.close() }
        }
        sui.show_modal_dialog = { ctx, md in
            MainActor.assumeIsolated { SessionWindowController.from(ctx).showModalDialog(md) }
        }
        sui.show_alert = { ctx, title, message in
            let t = String(cString: title!)
            let m = String(cString: message!)
            MainActor.assumeIsolated {
                makeAlert(title: t, message: m).beginSheetModal(for: SessionWindowController.from(ctx).window)
            }
        }
        return sui
    }

    private static func from(_ ctx: UnsafeMutableRawPointer?) -> SessionWindowController {
        Unmanaged<SessionWindowController>.fromOpaque(ctx!).takeUnretainedValue()
    }

    private func showModalDialog(_ md: ui.ModalDialog) {
        switch md {
        case .open_audio_file:
            showOpenAudioFilePanel(over: window, sid: sid)
        @unknown default:
            assertionFailure("Unknown modal dialog")
        }
    }

    func windowShouldClose(_ sender: NSWindow) -> Bool {
        post { [sid] in app.handle(sid, appmsg.CloseCommand()) }
        return false
    }

    func windowWillClose(_ notification: Notification) {
        onClosed()
    }
}

struct SessionView: View {
    let sid: app.SessionId
    let data: appstate.AudioFileData
    @State private var isDropTargeted = false

    var body: some View {
        VStack(spacing: 12) {
            Text(String(data.filename))
                .font(.title)
                .textSelection(.enabled)
            Grid(alignment: .leading, horizontalSpacing: 12, verticalSpacing: 6) {
                GridRow {
                    Text(AppConstants.labelSampleRate).foregroundStyle(.secondary)
                    Text("\(data.sample_rate) Hz")
                }
                GridRow {
                    Text(AppConstants.labelLength).foregroundStyle(.secondary)
                    Text("\(data.length_sec, format: .number.precision(.fractionLength(3))) s")
                }
            }
        }
        .padding()
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .overlay {
            if isDropTargeted {
                RoundedRectangle(cornerRadius: 8)
                    .strokeBorder(Color.accentColor, lineWidth: 3)
                    .padding(4)
            }
        }
        .openAudioFilesOnDrop(from: sid, isTargeted: $isDropTargeted)
    }
}
