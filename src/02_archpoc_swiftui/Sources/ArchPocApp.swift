import SwiftUI

@main
struct ArchPocApp: App {
    @State private var model = AppModel.shared

    var body: some Scene {
        Window("ArchPoc", id: "main") {
            ContentView().environment(model)
        }
        .windowResizability(.contentSize)
    }
}
