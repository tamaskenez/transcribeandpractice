import ArchPoc
import Foundation
import Observation

// Observable view of the C++ AppState, with no copy of its own: the getters read straight from the C++ state.
// The App notifies changes per field through the UI function pointers (x_changed etc.). Those only
// tell the registrar that the field changed, which invalidates the views that read it. The value is read again only
// when such a view is re-evaluated.
// Upstream messages are posted asynchronously to the main queue.
//
// The Observable conformance is written by hand (not with the @Observable macro) because we need explicit
// access()/withMutation() calls for values that live outside this class.
@MainActor
final class AppModel: Observable {
    static let shared = AppModel()

    private let registrar = ObservationRegistrar()

    var x: Int {
        registrar.access(self, keyPath: \.x)
        return Int(appstate.x())
    }

    var y: Int {
        registrar.access(self, keyPath: \.y)
        return Int(appstate.y())
    }

    var sum: Int {
        registrar.access(self, keyPath: \.sum)
        return Int(appstate.sum())
    }

    // Swift-only UI state.
    private var _alertMessage: String?
    var alertMessage: String? {
        get {
            registrar.access(self, keyPath: \.alertMessage)
            return _alertMessage
        }
        set {
            registrar.withMutation(of: self, keyPath: \.alertMessage) { _alertMessage = newValue }
        }
    }

    private init() {
        app.initialize()
        // The callbacks reach the model through AppModel.shared, so no context is needed.
        app.set_ui(UI(
            context: nil,
            display_alert: { _, s in
                let message = String(cString: s!)
                MainActor.assumeIsolated { AppModel.shared.alertMessage = message }
            },
            x_changed: { _ in MainActor.assumeIsolated { AppModel.shared.changed(\.x) } },
            y_changed: { _ in MainActor.assumeIsolated { AppModel.shared.changed(\.y) } },
            sum_changed: { _ in MainActor.assumeIsolated { AppModel.shared.changed(\.sum) } }
        ))
    }

    // The C++ state has already changed; this only notifies the observers.
    private func changed<T>(_ keyPath: KeyPath<AppModel, T>) {
        registrar.withMutation(of: self, keyPath: keyPath) {}
    }

    func sendDragBegin(_ p: CGPoint) {
        let m = appmsg.DragBegin(x: Int32(p.x.rounded()), y: Int32(p.y.rounded()))
        DispatchQueue.main.async { app.handle(m) }
    }

    func sendDragMove(_ p: CGPoint) {
        let m = appmsg.DragMove(x: Int32(p.x.rounded()), y: Int32(p.y.rounded()))
        DispatchQueue.main.async { app.handle(m) }
    }

    func sendDragEnd() {
        DispatchQueue.main.async { app.handle(appmsg.DragEnd()) }
    }

    func sendMirror() {
        DispatchQueue.main.async { app.handle(appmsg.Mirror()) }
    }
}
