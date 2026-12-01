import SwiftUI

@main
struct ColorDemoApp: App {
    var body: some Scene {
        Window("macOS Dynamic System Colors", id: "main") {
            ContentView()
        }
        .defaultSize(width: 1280, height: 860)
    }
}

enum DemoAppearance: String, CaseIterable, Identifiable {
    case aqua, darkAqua, vibrantLight, vibrantDark

    var id: Self { self }

    var name: NSAppearance.Name {
        switch self {
        case .aqua: .aqua
        case .darkAqua: .darkAqua
        case .vibrantLight: .vibrantLight
        case .vibrantDark: .vibrantDark
        }
    }

    var isVibrant: Bool { self == .vibrantLight || self == .vibrantDark }

    /// For the parts of the window outside of the demo area.
    var colorScheme: ColorScheme { self == .aqua || self == .vibrantLight ? .light : .dark }
}

struct ContentView: View {
    /// The initial value can be set on the command line: `-appearance vibrantDark`
    @State private var appearance =
        UserDefaults.standard.string(forKey: "appearance").flatMap(DemoAppearance.init) ?? .aqua

    var body: some View {
        VStack(spacing: 0) {
            Picker("Appearance", selection: $appearance) {
                ForEach(DemoAppearance.allCases) { Text($0.rawValue).tag($0) }
            }
            .fixedSize()
            .padding(10)
            AppearanceHost(appearance: appearance) {
                DemoView()
            }
            .id(appearance) // The view hierarchy depends on the appearance.
        }
        .preferredColorScheme(appearance.colorScheme)
    }
}

/// Displays the content in the appearance.
///
/// The vibrant appearances are valid only in an NSVisualEffectView. In the other ones there must not be a visual effect
/// view among the ancestors, because AppKit switches its vibrancy-enabled descendants (e.g. labels) to the vibrant
/// counterpart of the appearance.
struct AppearanceHost<Content: View>: NSViewRepresentable {
    let appearance: DemoAppearance
    @ViewBuilder let content: Content

    func makeNSView(context: Context) -> NSView {
        let container: NSView
        if appearance.isVibrant {
            let effectView = NSVisualEffectView()
            effectView.material = .sidebar
            effectView.blendingMode = .behindWindow
            effectView.state = .active
            container = effectView
        } else {
            container = NSView()
        }
        container.appearance = NSAppearance(named: appearance.name)

        let hosting = NSHostingView(rootView: content)
        hosting.sizingOptions = []
        hosting.safeAreaRegions = [] // The outer view already avoids the title bar.
        hosting.autoresizingMask = [.width, .height]
        hosting.frame = container.bounds
        container.addSubview(hosting)
        return container
    }

    func updateNSView(_ nsView: NSView, context: Context) {}

    func sizeThatFits(_ proposal: ProposedViewSize, nsView: NSView, context: Context) -> CGSize? {
        proposal.replacingUnspecifiedDimensions(by: CGSize(width: 800, height: 600))
    }
}
