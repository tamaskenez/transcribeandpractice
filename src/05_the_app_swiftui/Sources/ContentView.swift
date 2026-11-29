import SwiftUI

struct ContentView: View {
    @Environment(AppModel.self) private var model

    var body: some View {
        let path = model.audioFilePath
        Group {
            if path.isEmpty {
                // The shortcut is platform specific, so it is not part of the shared hint.
                Text("\(AppConstants.openAudioFileHint) (⌘O)")
                    .foregroundStyle(.secondary)
            } else {
                Text(path)
                    .textSelection(.enabled)
            }
        }
        .padding()
        .frame(
            minWidth: CGFloat(AppConstants.mainWindowMinWidth),
            minHeight: CGFloat(AppConstants.mainWindowMinHeight)
        )
    }
}
