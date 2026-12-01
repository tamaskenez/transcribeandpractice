// AppKit views displaying NSColors.
//
// SwiftUI's Color(nsColor:) resolves the colors as if the vibrant appearances were aqua and darkAqua. AppKit views use
// their effective appearance, so everything which demonstrates a color is an AppKit view, SwiftUI does only the layout.

import SwiftUI

/// A filled, optionally rounded and bordered rectangle. It's an NSBox because the background colors support Desktop
/// Tinting only there.
struct ColorBox: NSViewRepresentable {
    var fill: NSColor = .clear
    var border: NSColor?
    var borderWidth: CGFloat = 1
    var radius: CGFloat = 0
    /// Must be set for foreground colors (separators etc.): in the vibrant appearances they are meant to be blended with
    /// what's behind them. Background colors are not. Labels (ColorText) need no flag, NSTextField decides by itself.
    var foreground = false

    final class Box: NSBox {
        var isForeground = false
        override var allowsVibrancy: Bool { isForeground }
    }

    func makeNSView(context: Context) -> Box {
        let box = Box()
        box.isForeground = foreground
        box.boxType = .custom
        box.titlePosition = .noTitle
        box.contentViewMargins = .zero
        return box
    }

    func updateNSView(_ box: Box, context: Context) {
        box.fillColor = fill
        box.borderColor = border ?? .clear
        box.borderWidth = border == nil ? 0 : borderWidth
        box.cornerRadius = radius
    }

    func sizeThatFits(_ proposal: ProposedViewSize, nsView: Box, context: Context) -> CGSize? {
        proposal.replacingUnspecifiedDimensions()
    }
}

/// A single-line static text.
struct ColorText: NSViewRepresentable {
    let text: String
    let color: NSColor
    var size: CGFloat = 12
    var weight: NSFont.Weight = .regular
    var underlined = false

    init(
        _ text: String, _ color: NSColor, size: CGFloat = 12, weight: NSFont.Weight = .regular,
        underlined: Bool = false
    ) {
        self.text = text
        self.color = color
        self.size = size
        self.weight = weight
        self.underlined = underlined
    }

    func makeNSView(context: Context) -> NSTextField {
        NSTextField(labelWithString: "")
    }

    func updateNSView(_ field: NSTextField, context: Context) {
        let font = NSFont.systemFont(ofSize: size, weight: weight)
        field.font = font
        field.textColor = color
        if underlined {
            field.attributedStringValue = NSAttributedString(string: text, attributes: [
                .font: font, .foregroundColor: color, .underlineStyle: NSUnderlineStyle.single.rawValue,
            ])
        } else {
            field.stringValue = text
        }
    }

    func sizeThatFits(_ proposal: ProposedViewSize, nsView: NSTextField, context: Context) -> CGSize? {
        nsView.intrinsicContentSize
    }
}

/// A system material.
struct MaterialBox: NSViewRepresentable {
    let material: NSVisualEffectView.Material
    var emphasized = false
    var radius: CGFloat = 0

    func makeNSView(context: Context) -> NSVisualEffectView {
        let view = NSVisualEffectView()
        view.blendingMode = .withinWindow
        view.state = .active
        view.wantsLayer = true
        return view
    }

    func updateNSView(_ view: NSVisualEffectView, context: Context) {
        view.material = material
        view.isEmphasized = emphasized
        view.layer?.cornerRadius = radius
        view.layer?.masksToBounds = true
    }

    func sizeThatFits(_ proposal: ProposedViewSize, nsView: NSVisualEffectView, context: Context) -> CGSize? {
        proposal.replacingUnspecifiedDimensions()
    }
}

/// Custom drawing with colors that must be resolved in the effective appearance.
struct ColorCanvas: NSViewRepresentable {
    let draw: (NSRect) -> Void

    final class CanvasView: NSView {
        var drawing: (NSRect) -> Void = { _ in }

        override func draw(_ dirtyRect: NSRect) {
            drawing(bounds)
        }

        override func viewDidChangeEffectiveAppearance() {
            super.viewDidChangeEffectiveAppearance()
            needsDisplay = true
        }
    }

    func makeNSView(context: Context) -> CanvasView {
        CanvasView()
    }

    func updateNSView(_ view: CanvasView, context: Context) {
        view.drawing = draw
        view.needsDisplay = true
    }

    func sizeThatFits(_ proposal: ProposedViewSize, nsView: CanvasView, context: Context) -> CGSize? {
        proposal.replacingUnspecifiedDimensions()
    }
}
