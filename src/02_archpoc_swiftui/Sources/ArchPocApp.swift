import SwiftUI

@main
struct ArchPocApp: App {
    var body: some Scene {
        Window("ArchPoc", id: "main") {
            ContentView().environment(AppModel.shared)
        }
        .windowResizability(.contentSize)
    }
}
