import AppKit
import Foundation
import Observation
import TheApp
import UniformTypeIdentifiers

// Posts a message (or any work) asynchronously to the main queue, so the App is never re-entered from a UI callback.
// DispatchQueue, not Task: it keeps FIFO order. Usage: post { app.handle(appmsg.FileOpenCommand()) }
@MainActor
func post(_ work: @escaping @MainActor () -> Void) {
    DispatchQueue.main.async(execute: work)
}

// Observable view of the C++ AppState, with no copy of its own: the getters read straight from the C++ state.
// The App notifies changes per field through the UI function pointers (audio_file_path_changed etc.). Those only tell
// the registrar that the field changed, which invalidates the views that read it. The value is read again only when
// such a view is re-evaluated.
//
// The Observable conformance is written by hand (not with the @Observable macro) because we need explicit
// access()/withMutation() calls for values that live outside this class.
@MainActor
final class AppModel: Observable {
    static let shared = AppModel()

    private let registrar = ObservationRegistrar()

    // Empty if no file has been chosen.
    var audioFilePath: String {
        registrar.access(self, keyPath: \.audioFilePath)
        return String(cString: appstate.audio_file_path())
    }

    private init() {
        app.initialize()
        // The callbacks reach the model through AppModel.shared, so no context is needed.
        app.set_ui(UI(
            ctx: nil,
            show_open_audio_file_dialog: { _ in
                MainActor.assumeIsolated { AppModel.showOpenAudioFileDialog() }
            },
            audio_file_path_changed: { _ in MainActor.assumeIsolated { AppModel.shared.changed(\.audioFilePath) } }
        ))
    }

    func quit() {
        app.set_ui(UI())
        app.quit()
    }

    // The C++ state has already changed; this only notifies the observers.
    private func changed<T>(_ keyPath: KeyPath<AppModel, T>) {
        registrar.withMutation(of: self, keyPath: keyPath) {}
    }

    // Non-modal: the panel's completion handler runs later on the main thread, the App isn't blocked meanwhile.
    private static func showOpenAudioFileDialog() {
        let panel = NSOpenPanel()
        panel.allowedContentTypes = [.audio]
        panel.canChooseFiles = true
        panel.canChooseDirectories = false
        panel.allowsMultipleSelection = false
        panel.begin { response in
            guard response == .OK, let url = panel.url else { return }
            let path = url.path(percentEncoded: false)
            MainActor.assumeIsolated {
                post { app.handle(appmsg.OpenAudioFile(path: std.string(path))) }
            }
        }
    }
}
