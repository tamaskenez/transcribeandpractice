import ArchPoc
import SwiftUI

struct ContentView: View {
    @Environment(AppModel.self) private var model

    var body: some View {
        VStack(alignment: .leading, spacing: 12) {
            HStack(spacing: 16) {
                Text("x: \(model.x)")
                Text("y: \(model.y)")
                Text("sum: \(model.sum)")
            }
            .monospacedDigit()
            Button("Mirror") { model.sendMirror() }
            DragCanvas()
        }
        .padding()
        .alert(
            model.alertMessage ?? "",
            isPresented: Binding(
                get: { model.alertMessage != nil },
                set: { if !$0 { model.alertMessage = nil } }
            )
        ) {
            Button("OK") {}
        }
    }
}

// canvas_size x canvas_size area with a circle at (AppState::x, AppState::y), origin at the top-left corner.
// Only forwards the pointer positions to the App, which implements the dragging.
struct DragCanvas: View {
    static let size = CGFloat(appstate.canvas_size)
    static let radius: CGFloat = 10

    @Environment(AppModel.self) private var model
    // Reset by SwiftUI when the gesture ends or is cancelled, which then sends DragEnd (onEnded isn't called on
    // cancel).
    @GestureState private var isDragging = false

    var body: some View {
        ZStack(alignment: .topLeading) {
            Rectangle().fill(.background).border(.separator)
            Circle()
                .fill(.tint)
                .frame(width: 2 * Self.radius, height: 2 * Self.radius)
                .position(x: CGFloat(model.x), y: CGFloat(model.y))
                .gesture(drag)
        }
        .frame(width: Self.size, height: Self.size)
        .clipped()
        .coordinateSpace(.named("canvas"))
        .onChange(of: isDragging) { _, dragging in
            if !dragging {
                model.sendDragEnd()
            }
        }
    }

    private var drag: some Gesture {
        DragGesture(minimumDistance: 0, coordinateSpace: .named("canvas"))
            .updating($isDragging) { value, dragging, _ in
                if !dragging {
                    dragging = true
                    model.sendDragBegin(value.startLocation)
                }
                model.sendDragMove(value.location)
            }
    }
}
