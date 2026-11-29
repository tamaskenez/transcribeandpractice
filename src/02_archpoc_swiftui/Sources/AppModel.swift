import ArchPocShell
import Foundation
import Observation

// Observable view of the C++ AppState, with no copy of its own: the getters read straight from the C++ state.
// The App notifies changes per field through the UI interface (x_changed etc., forwarded by AppShell). Those only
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
        return Int(get_app_state().pointee.x)
    }

    var y: Int {
        registrar.access(self, keyPath: \.y)
        return Int(get_app_state().pointee.y)
    }

    var sum: Int {
        registrar.access(self, keyPath: \.sum)
        return Int(get_app_state().pointee.sum)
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
        start_app_shell(UICallbacks(
            display_alert: { s in
                let message = String(cString: s!)
                MainActor.assumeIsolated { AppModel.shared.alertMessage = message }
            },
            x_changed: { MainActor.assumeIsolated { AppModel.shared.changed(\.x) } },
            y_changed: { MainActor.assumeIsolated { AppModel.shared.changed(\.y) } },
            sum_changed: { MainActor.assumeIsolated { AppModel.shared.changed(\.sum) } }
        ))
    }

    // The C++ state has already changed; this only notifies the observers.
    private func changed<T>(_ keyPath: KeyPath<AppModel, T>) {
        registrar.withMutation(of: self, keyPath: keyPath) {}
    }

    func sendSetXY(x: Int, y: Int) {
        let m = ArchPocShell.msg.SetXY(x: Int32(x), y: Int32(y))
        DispatchQueue.main.async { send_to_app(m) }
    }

    func sendMirror() {
        DispatchQueue.main.async { send_to_app(ArchPocShell.msg.Mirror()) }
    }
}
