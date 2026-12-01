// Demonstrates the colors listed in
// https://developer.apple.com/design/human-interface-guidelines/color#dynamic-system-colors (macOS), each used as
// intended by its documentation.

import SwiftUI

struct DemoView: View {
    var body: some View {
        ScrollView([.vertical, .horizontal]) {
            HStack(alignment: .top, spacing: 28) {
                VStack(alignment: .leading, spacing: 22) {
                    LabelsDemo()
                    DocumentDemo()
                    TextFieldDemo()
                }
                .frame(width: 370)
                VStack(alignment: .leading, spacing: 22) {
                    TableDemo()
                    ListDemo()
                    MenuDemo()
                    WindowDemo()
                }
                .frame(width: 390)
                VStack(alignment: .leading, spacing: 22) {
                    ControlsDemo()
                    LightAndShadowDemo()
                    BackgroundsDemo()
                    NativeDemo()
                }
                .frame(width: 400)
            }
            .padding(20)
        }
    }
}

struct DemoSection<Content: View>: View {
    let title: String
    @ViewBuilder let content: Content

    init(_ title: String, @ViewBuilder content: () -> Content) {
        self.title = title
        self.content = content()
    }

    var body: some View {
        VStack(alignment: .leading, spacing: 8) {
            ColorText(title, .labelColor, size: 14, weight: .semibold)
            ColorBox(fill: .separatorColor, foreground: true).frame(height: 1)
            content
        }
        .frame(maxWidth: .infinity, alignment: .leading)
    }
}

// MARK: - Text

struct LabelsDemo: View {
    var body: some View {
        DemoSection("Labels") {
            ColorText("labelColor: the most important text", .labelColor, size: 15)
            ColorText("secondaryLabelColor: subheads, additional information", .secondaryLabelColor)
            ColorText("tertiaryLabelColor: disabled and less important text", .tertiaryLabelColor)
            // Watermark text.
            ColorText("quaternaryLabelColor", .quaternaryLabelColor, size: 30, weight: .bold)
            // Separators between text items.
            HStack(spacing: 8) {
                ColorText("Text items", .labelColor)
                ColorText("|", .quaternaryLabelColor)
                ColorText("separated by", .labelColor)
                ColorText("|", .quaternaryLabelColor)
                ColorText("quaternaryLabelColor", .labelColor)
            }
            ColorText("linkColor: a link to other content", .linkColor, underlined: true)
            VStack(alignment: .leading, spacing: 5) {
                ColorText("A section of content", .labelColor)
                ColorBox(fill: .separatorColor, foreground: true).frame(height: 1)
                ColorText("Another one, with separatorColor between them", .labelColor)
            }
        }
    }
}

struct DocumentDemo: View {
    var body: some View {
        DemoSection("Document") {
            VStack(spacing: 8) {
                VStack(alignment: .leading, spacing: 7) {
                    ColorText("textColor on textBackgroundColor", .textColor)
                    SelectedText(
                        text: "selectedTextColor on selectedTextBackgroundColor",
                        color: .selectedTextColor, background: .selectedTextBackgroundColor
                    )
                    VStack(alignment: .leading, spacing: 0) {
                        SelectedText(
                            text: "unemphasizedSelectedTextColor on",
                            color: .unemphasizedSelectedTextColor,
                            background: .unemphasizedSelectedTextBackgroundColor
                        )
                        SelectedText(
                            text: "unemphasizedSelectedTextBackgroundColor (not key)",
                            color: .unemphasizedSelectedTextColor,
                            background: .unemphasizedSelectedTextBackgroundColor
                        )
                    }
                    HStack(spacing: 2) {
                        ColorText("Search result:", .textColor)
                        // The find indicator is yellow in all appearances, so its text is always black.
                        ColorText("findHighlightColor", .black)
                            .padding(.horizontal, 3)
                            .background(ColorBox(fill: .findHighlightColor, radius: 4))
                        ColorText("in the text", .textColor)
                    }
                }
                .padding(14)
                .frame(maxWidth: .infinity, alignment: .leading)
                .background(ColorBox(fill: .textBackgroundColor))
                ColorText("underPageBackgroundColor around the page", .labelColor)
            }
            .padding(.horizontal, 16)
            .padding(.top, 16)
            .padding(.bottom, 8)
            .background(ColorBox(fill: .underPageBackgroundColor))
        }
    }
}

struct SelectedText: View {
    let text: String
    let color: NSColor
    let background: NSColor

    var body: some View {
        ColorText(text, color).background(ColorBox(fill: background))
    }
}

struct TextFieldDemo: View {
    var body: some View {
        DemoSection("Text fields") {
            field("placeholderTextColor on textBackgroundColor", .placeholderTextColor)
            field("textColor, keyboardFocusIndicatorColor around", .textColor)
                .padding(3)
                .background(ColorBox(border: .keyboardFocusIndicatorColor, borderWidth: 3, radius: 7))
                .padding(-3)
        }
    }

    private func field(_ text: String, _ color: NSColor) -> some View {
        ColorText(text, color)
            .padding(.horizontal, 6)
            .padding(.vertical, 4)
            .frame(maxWidth: .infinity, alignment: .leading)
            .background(ColorBox(fill: .textBackgroundColor, radius: 5))
            .overlay(ColorBox(border: .separatorColor, radius: 5, foreground: true))
    }
}

// MARK: - Content

struct TableDemo: View {
    private struct Row: Identifiable {
        let id: Int
        let text: String
        let detail: String
        let color: NSColor
        let background: NSColor
    }

    private var rows: [Row] {
        let alternating = NSColor.alternatingContentBackgroundColors
        func normal(_ i: Int) -> Row {
            let k = i % alternating.count
            return Row(
                id: i, text: "alternatingContentBackgroundColors[\(k)]", detail: "Row \(i + 1)", color: .labelColor,
                background: alternating[k]
            )
        }
        return [
            normal(0),
            normal(1),
            normal(2),
            Row(
                id: 3, text: "alternateSelectedControlTextColor", detail: "Selected, key",
                color: .alternateSelectedControlTextColor, background: .selectedContentBackgroundColor
            ),
            normal(4),
            Row(
                id: 5, text: "unemphasizedSelectedContent…Color", detail: "Selected, not key", color: .labelColor,
                background: .unemphasizedSelectedContentBackgroundColor
            ),
            normal(6),
            normal(7),
        ]
    }

    var body: some View {
        DemoSection("Table") {
            VStack(spacing: 0) {
                tableRow("headerTextColor", "headerTextColor", .headerTextColor, size: 11, weight: .semibold)
                gridLine
                ForEach(rows) { row in
                    tableRow(row.text, row.detail, row.color)
                        .background(ColorBox(fill: row.background))
                    gridLine
                }
            }
            .background(ColorBox(fill: .controlBackgroundColor))
            ForEach(
                [
                    "gridColor: the lines", "selectedContentBackgroundColor: behind the selection, key",
                    "unemphasizedSelectedContentBackgroundColor: behind the selection, not key",
                ], id: \.self
            ) {
                ColorText($0, .secondaryLabelColor, size: 10)
            }
        }
    }

    private var gridLine: some View {
        ColorBox(fill: .gridColor, foreground: true).frame(height: 1)
    }

    private func tableRow(
        _ text: String, _ detail: String, _ color: NSColor, size: CGFloat = 12, weight: NSFont.Weight = .regular
    ) -> some View {
        HStack(spacing: 0) {
            ColorText(text, color, size: size, weight: weight)
                .padding(.leading, 6)
                .frame(width: 268, alignment: .leading)
            ColorBox(fill: .gridColor, foreground: true).frame(width: 1)
            ColorText(detail, color, size: size, weight: weight)
                .padding(.leading, 6)
                .frame(maxWidth: .infinity, alignment: .leading)
        }
        .frame(height: 22)
    }
}

struct ListDemo: View {
    var body: some View {
        DemoSection("List") {
            VStack(alignment: .leading, spacing: 0) {
                row("labelColor on controlBackgroundColor", .labelColor)
                row("alternateSelectedControlTextColor (selected, key)", .alternateSelectedControlTextColor)
                    .background(ColorBox(fill: .selectedContentBackgroundColor, radius: 5))
                row("labelColor (selected, not key)", .labelColor)
                    .background(ColorBox(fill: .unemphasizedSelectedContentBackgroundColor, radius: 5))
            }
            .padding(6)
            .background(ColorBox(fill: .controlBackgroundColor, radius: 6))
            .overlay(ColorBox(border: .separatorColor, radius: 6, foreground: true))
        }
    }

    private func row(_ text: String, _ color: NSColor) -> some View {
        ColorText(text, color)
            .padding(.horizontal, 6)
            .frame(maxWidth: .infinity, minHeight: 22, alignment: .leading)
    }
}

struct MenuDemo: View {
    var body: some View {
        DemoSection("Menu") {
            VStack(alignment: .leading, spacing: 0) {
                item("labelColor", .labelColor)
                // There is no color for the background of the selected item, NSColor.selectedMenuItemColor is
                // deprecated in favor of this material.
                item("selectedMenuItemTextColor on the selection material", .selectedMenuItemTextColor)
                    .background(MaterialBox(material: .selection, emphasized: true, radius: 5))
                ColorBox(fill: .separatorColor, foreground: true)
                    .frame(height: 1)
                    .padding(.horizontal, 10)
                    .padding(.vertical, 5)
                item("tertiaryLabelColor (disabled)", .tertiaryLabelColor)
            }
            .padding(5)
            .background(MaterialBox(material: .menu, radius: 8))
            .overlay(ColorBox(border: .separatorColor, radius: 8, foreground: true))
        }
    }

    private func item(_ text: String, _ color: NSColor) -> some View {
        ColorText(text, color)
            .padding(.horizontal, 10)
            .frame(maxWidth: .infinity, minHeight: 22, alignment: .leading)
    }
}

struct WindowDemo: View {
    var body: some View {
        DemoSection("Window") {
            VStack(spacing: 0) {
                ZStack {
                    HStack(spacing: 7) {
                        ForEach([NSColor.systemRed, .systemYellow, .systemGreen], id: \.self) { color in
                            ColorBox(fill: color, radius: 5.5).frame(width: 11, height: 11)
                        }
                        Spacer()
                    }
                    ColorText("windowFrameTextColor", .windowFrameTextColor, size: 12, weight: .semibold)
                }
                .padding(.horizontal, 10)
                .frame(height: 28)
                ColorText("labelColor on windowBackgroundColor", .labelColor)
                    .frame(maxWidth: .infinity, minHeight: 44)
            }
            .background(ColorBox(fill: .windowBackgroundColor, radius: 9))
            .overlay(ColorBox(border: .separatorColor, radius: 9, foreground: true))
        }
    }
}

// MARK: - Controls

struct ControlsDemo: View {
    var body: some View {
        DemoSection("Controls") {
            button("controlTextColor on controlColor", .controlTextColor, .controlColor)
            button("selectedControlTextColor on selectedControlColor", .selectedControlTextColor, .selectedControlColor)
            button("disabledControlTextColor on controlColor", .disabledControlTextColor, .controlColor)
            button("controlTextColor, keyboardFocusIndicatorColor around", .controlTextColor, .controlColor)
                .padding(3)
                .background(ColorBox(border: .keyboardFocusIndicatorColor, borderWidth: 3, radius: 9))
                .padding(-3)
            HStack(spacing: 8) {
                ColorText("✓", .alternateSelectedControlTextColor, size: 11, weight: .bold)
                    .frame(width: 16, height: 16)
                    .background(ColorBox(fill: .controlAccentColor, radius: 4))
                ColorBox(fill: .controlAccentColor, radius: 2).frame(width: 60, height: 4)
                ColorText("controlAccentColor", .labelColor)
            }
            // An enum, not a color. The function which returns its color is deprecated in favor of controlAccentColor.
            ColorText("currentControlTint: \(tintName)", .labelColor)
        }
    }

    private var tintName: String {
        let tint = NSColor.currentControlTint
        return switch tint {
        case .blueControlTint: "blueControlTint"
        case .graphiteControlTint: "graphiteControlTint"
        case .clearControlTint: "clearControlTint"
        case .defaultControlTint: "defaultControlTint"
        @unknown default: "unknown (\(tint.rawValue))"
        }
    }

    private func button(_ text: String, _ color: NSColor, _ face: NSColor) -> some View {
        ColorText(text, color)
            .padding(.horizontal, 12)
            .padding(.vertical, 4)
            .background(ColorBox(fill: face, radius: 6))
            .overlay(ColorBox(border: .separatorColor, radius: 6, foreground: true))
    }
}

struct LightAndShadowDemo: View {
    var body: some View {
        DemoSection("Light and shadow") {
            ColorText("highlightColor on the lit edges, shadowColor below", .labelColor)
                .frame(maxWidth: .infinity, minHeight: 34)
                .background(ColorCanvas(draw: drawRaised))
                .padding(.bottom, 6)
            ramp("highlight(withLevel:)") { NSColor.controlAccentColor.highlight(withLevel: $0) }
            ramp("shadow(withLevel:)") { NSColor.controlAccentColor.shadow(withLevel: $0) }
        }
    }

    /// A raised object lit from the top left.
    private func drawRaised(_ bounds: NSRect) {
        let body = NSRect(x: bounds.minX + 6, y: bounds.minY + 6, width: bounds.width - 12, height: bounds.height - 8)

        NSGraphicsContext.saveGraphicsState()
        let shadow = NSShadow()
        shadow.shadowColor = .shadowColor
        shadow.shadowOffset = NSSize(width: 2, height: -2)
        shadow.shadowBlurRadius = 4
        shadow.set()
        NSColor.windowBackgroundColor.setFill()
        body.fill()
        NSGraphicsContext.restoreGraphicsState()

        NSColor.highlightColor.setFill()
        NSRect(x: body.minX, y: body.maxY - 2, width: body.width, height: 2).fill()
        NSRect(x: body.minX, y: body.minY, width: 2, height: body.height).fill()
    }

    /// From the accent color towards highlightColor or shadowColor.
    private func ramp(_ title: String, color: @escaping (CGFloat) -> NSColor?) -> some View {
        HStack(spacing: 8) {
            ColorCanvas { bounds in
                let steps = 11
                let width = bounds.width / CGFloat(steps)
                for i in 0..<steps {
                    guard let color = color(CGFloat(i) / CGFloat(steps - 1)) else { continue }
                    color.setFill()
                    NSRect(x: bounds.minX + CGFloat(i) * width, y: bounds.minY, width: width, height: bounds.height)
                        .fill()
                }
            }
            .frame(width: 220, height: 16)
            ColorText(title, .labelColor)
        }
    }
}

/// The documentation advises against drawing with these colors, visual effect views with the corresponding material
/// should be used instead.
struct BackgroundsDemo: View {
    var body: some View {
        DemoSection("Background colors and their materials") {
            pair("windowBackgroundColor", .windowBackgroundColor, ".windowBackground", .windowBackground)
            pair("controlBackgroundColor", .controlBackgroundColor, ".contentBackground", .contentBackground)
            pair("underPageBackgroundColor", .underPageBackgroundColor, ".underPageBackground", .underPageBackground)
        }
    }

    private func pair(
        _ colorName: String, _ color: NSColor, _ materialName: String, _ material: NSVisualEffectView.Material
    ) -> some View {
        HStack(spacing: 0) {
            ColorText(colorName, .labelColor)
                .frame(maxWidth: .infinity, minHeight: 26)
                .background(ColorBox(fill: color))
            ColorText(materialName, .labelColor)
                .frame(maxWidth: .infinity, minHeight: 26)
                .background(MaterialBox(material: material))
        }
        .overlay(ColorBox(border: .separatorColor, foreground: true))
    }
}

/// System controls, for comparison.
struct NativeDemo: View {
    var body: some View {
        DemoSection("System controls for comparison") {
            HStack {
                Button("Button") {}
                Button("Default") {}.buttonStyle(.borderedProminent)
                Button("Disabled") {}.disabled(true)
                Toggle("Checkbox", isOn: .constant(true))
            }
            HStack {
                TextField("Placeholder", text: .constant(""))
                Slider(value: .constant(0.5))
            }
        }
    }
}
