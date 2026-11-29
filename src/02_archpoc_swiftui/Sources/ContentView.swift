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

// 256 x 256 area with a circle at (AppState::x, AppState::y), origin at the top-left corner.
struct DragCanvas: View {
    static let size: CGFloat = 256
    static let radius: CGFloat = 10

    @Environment(AppModel.self) private var model
    // Circle position at the start of the current drag.
    @State private var dragStart: CGPoint?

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
    }

    private var drag: some Gesture {
        DragGesture(minimumDistance: 0)
            .onChanged { value in
                let start = dragStart ?? CGPoint(x: model.x, y: model.y)
                dragStart = start
                let x = clamp(start.x + value.translation.width)
                let y = clamp(start.y + value.translation.height)
                model.sendSetXY(x: Int(x.rounded()), y: Int(y.rounded()))
            }
            .onEnded { _ in dragStart = nil }
    }

    private func clamp(_ v: CGFloat) -> CGFloat {
        min(max(v, 0), Self.size - 1)
    }
}
