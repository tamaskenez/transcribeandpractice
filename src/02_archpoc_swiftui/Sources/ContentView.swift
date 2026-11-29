import ArchPocShell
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
    static let size = CGFloat(canvas_size)
    static let radius: CGFloat = 10

    @Environment(AppModel.self) private var model
    @State private var isDragging = false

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
    }

    private var drag: some Gesture {
        DragGesture(minimumDistance: 0, coordinateSpace: .named("canvas"))
            .onChanged { value in
                if !isDragging {
                    isDragging = true
                    model.sendDragBegin(value.startLocation)
                }
                model.sendDragMove(value.location)
            }
            .onEnded { _ in
                isDragging = false
                model.sendDragEnd()
            }
    }
}
