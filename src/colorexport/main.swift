// Dumps the macOS system colors (systemRed etc.) and dynamic colors (label, windowBackground etc.) for the aqua and
// darkAqua appearances into macos_colors.h and macos_colors.cpp.
//
// Usage: ColorExport <output-dir>
//
// The colors are converted to 8-bit sRGB. The values depend on the macOS version, on the SDK this tool was built with
// and on the user's settings: run it with the default accent and highlight colors and without increased contrast.

import AppKit

struct ColorGroup {
    let title: String
    /// C++ member name, color.
    let colors: [(name: String, color: NSColor)]
}

// AppKit documents two alternating content background colors.
let alternating = NSColor.alternatingContentBackgroundColors
guard alternating.count == 2 else {
    fail("expected 2 alternatingContentBackgroundColors, got \(alternating.count)")
}

// The colors in the order of NSColor.h. Not included: deprecated colors and the ones which don't depend on the
// appearance (NSColor.red etc.), and scrubberTexturedBackground, which is a pattern.
let groups = [
    ColorGroup(title: "Foreground colors", colors: [
        ("label", .labelColor),
        ("secondary_label", .secondaryLabelColor),
        ("tertiary_label", .tertiaryLabelColor),
        ("quaternary_label", .quaternaryLabelColor),
        ("quinary_label", .quinaryLabel),
        ("link", .linkColor),
        ("placeholder_text", .placeholderTextColor),
        ("window_frame_text", .windowFrameTextColor),
        ("selected_menu_item_text", .selectedMenuItemTextColor),
        ("alternate_selected_control_text", .alternateSelectedControlTextColor),
        ("header_text", .headerTextColor),
        ("separator", .separatorColor),
        ("grid", .gridColor),
    ]),
    ColorGroup(title: "Background colors", colors: [
        ("window_background", .windowBackgroundColor),
        ("under_page_background", .underPageBackgroundColor),
        ("control_background", .controlBackgroundColor),
        ("selected_content_background", .selectedContentBackgroundColor),
        ("unemphasized_selected_content_background", .unemphasizedSelectedContentBackgroundColor),
        ("alternating_content_background_0", alternating[0]),
        ("alternating_content_background_1", alternating[1]),
        ("find_highlight", .findHighlightColor),
    ]),
    ColorGroup(title: "Text colors", colors: [
        ("text", .textColor),
        ("text_background", .textBackgroundColor),
        ("text_insertion_point", .textInsertionPointColor),
        ("selected_text", .selectedTextColor),
        ("selected_text_background", .selectedTextBackgroundColor),
        ("unemphasized_selected_text_background", .unemphasizedSelectedTextBackgroundColor),
        ("unemphasized_selected_text", .unemphasizedSelectedTextColor),
    ]),
    ColorGroup(title: "Control colors", colors: [
        ("control", .controlColor),
        ("control_text", .controlTextColor),
        ("selected_control", .selectedControlColor),
        ("selected_control_text", .selectedControlTextColor),
        ("disabled_control_text", .disabledControlTextColor),
        ("keyboard_focus_indicator", .keyboardFocusIndicatorColor),
    ]),
    ColorGroup(title: "System colors", colors: [
        ("system_red", .systemRed),
        ("system_green", .systemGreen),
        ("system_blue", .systemBlue),
        ("system_orange", .systemOrange),
        ("system_yellow", .systemYellow),
        ("system_brown", .systemBrown),
        ("system_pink", .systemPink),
        ("system_purple", .systemPurple),
        ("system_gray", .systemGray),
        ("system_teal", .systemTeal),
        ("system_indigo", .systemIndigo),
        ("system_mint", .systemMint),
        ("system_cyan", .systemCyan),
    ]),
    ColorGroup(title: "Fill colors", colors: [
        ("system_fill", .systemFill),
        ("secondary_system_fill", .secondarySystemFill),
        ("tertiary_system_fill", .tertiarySystemFill),
        ("quaternary_system_fill", .quaternarySystemFill),
        ("quinary_system_fill", .quinarySystemFill),
    ]),
    ColorGroup(title: "Other colors", colors: [
        ("control_accent", .controlAccentColor),
        ("highlight", .highlightColor),
        ("shadow", .shadowColor),
    ]),
]

/// C++ variable name, appearance.
let appearances: [(name: String, appearance: NSAppearance.Name)] = [
    ("aqua", .aqua),
    ("dark_aqua", .darkAqua),
]

func printError(_ message: String) {
    FileHandle.standardError.write(Data("ColorExport: \(message)\n".utf8))
}

func fail(_ message: String) -> Never {
    printError("error: \(message)")
    exit(1)
}

/// The color resolved in the appearance as a C++ initializer.
func cppInitializer(_ name: String, _ color: NSColor, in appearance: NSAppearance) -> String {
    var resolved: NSColor?
    appearance.performAsCurrentDrawingAppearance {
        // Extended, so that out-of-gamut colors can be detected.
        resolved = color.usingColorSpace(.extendedSRGB)
    }
    guard let resolved else {
        fail("\(name) can't be converted to RGB in \(appearance.name.rawValue)")
    }
    let components = [
        resolved.redComponent, resolved.greenComponent, resolved.blueComponent, resolved.alphaComponent,
    ]
    let bytes = components.map { component in
        let scaled = (component * 255).rounded()
        if !(0...255).contains(scaled) {
            printError("warning: \(name) is outside of the sRGB gamut in \(appearance.name.rawValue), clamped")
        }
        return String(format: "0x%02x", Int(min(max(scaled, 0), 255)))
    }
    return "{" + bytes.joined(separator: ", ") + "}"
}

func warnAboutNonDefaultSettings() {
    for key in ["AppleAccentColor", "AppleHighlightColor"] where UserDefaults.standard.object(forKey: key) != nil {
        printError("warning: \(key) is customized in the system settings, the exported colors will reflect that")
    }
    if NSWorkspace.shared.accessibilityDisplayShouldIncreaseContrast {
        printError("warning: increased contrast is on, the exported colors will reflect that")
    }
}

func main() {
    guard CommandLine.arguments.count == 2 else {
        fail("usage: ColorExport <output-dir>")
    }
    let outputDir = URL(fileURLWithPath: CommandLine.arguments[1], isDirectory: true)

    warnAboutNonDefaultSettings()

    let version = ProcessInfo.processInfo.operatingSystemVersion
    let banner = "// Generated by src/colorexport on macOS "
        + "\(version.majorVersion).\(version.minorVersion).\(version.patchVersion). Do not edit.\n"

    var members = ""
    var values = Array(repeating: "", count: appearances.count)
    for (groupIndex, group) in groups.enumerated() {
        members += (groupIndex == 0 ? "" : "\n") + "    // \(group.title)\n"
        for (name, color) in group.colors {
            members += "    Color \(name);\n"
            for (i, item) in appearances.enumerated() {
                guard let appearance = NSAppearance(named: item.appearance) else {
                    fail("appearance \(item.appearance.rawValue) is not available")
                }
                // Indented like clang-format does it.
                values[i] += "  .\(name) = \(cppInitializer(name, color, in: appearance)),\n"
            }
        }
    }

    let declarations = appearances.map { "extern const SystemColors \($0.name);\n" }.joined()
    let definitions = zip(appearances, values)
        .map { "const SystemColors \($0.name){\n\($1)};\n" }
        .joined(separator: "\n")

    let header = """
        \(banner)#pragma once

        #include <cstdint>

        namespace macos_colors
        {
        // sRGB, 8 bits per channel, alpha is not premultiplied.
        struct Color {
            uint8_t r, g, b, a;
        };

        struct SystemColors {
        \(members)};

        \(declarations)} // namespace macos_colors

        """
    let source = """
        \(banner)#include "macos_colors.h"

        namespace macos_colors
        {
        \(definitions)} // namespace macos_colors

        """

    do {
        try FileManager.default.createDirectory(at: outputDir, withIntermediateDirectories: true)
        for (name, content) in [("macos_colors.h", header), ("macos_colors.cpp", source)] {
            let url = outputDir.appendingPathComponent(name)
            try content.write(to: url, atomically: true, encoding: .utf8)
            print("Wrote \(url.path)")
        }
    } catch {
        fail(error.localizedDescription)
    }
}

main()
