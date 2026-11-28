import SwiftUI

struct ContentView: View {
    @Environment(AppState.self) private var state

    var body: some View {
        @Bindable var state = state
        VStack(spacing: 0) {
            MiddleSection()
            Divider()
            TransportPane()
        }
        .frame(minWidth: 600, maxWidth: .infinity, minHeight: 400, maxHeight: .infinity)
        .navigationTitle(state.windowTitle)
        .toolbar {
            ToolbarItem {
                Button("Zoom Out Full", systemImage: "arrow.left.and.right.square") {
                    state.manualViewChange()
                    state.zoomOutFull()
                }
                    .disabled(!state.canZoomOutFull)
                    .help("Zoom out to show the whole file")
            }
            ToolbarItem {
                Button("Zoom to Selection", systemImage: "arrow.right.and.line.vertical.and.arrow.left") {
                    state.manualViewChange()
                    state.zoomToSelection()
                }
                .disabled(!state.canZoomToSelection)
                .help("Zoom to the selection")
            }
            ToolbarItem {
                Text(state.selectionText)
                    .monospacedDigit()
                    .foregroundStyle(state.selection == nil ? .secondary : .primary)
                    .frame(minWidth: 220)
                    .padding(.horizontal, 8)
                    .help("Selection: start – end (length)")
                    .accessibilityLabel("Selection")
                    .accessibilityValue(state.selectionText)
            }
            ToolbarItem {
                Toggle(isOn: $state.followPlayhead) {
                    Label("Follow Playhead", systemImage: "scope")
                }
                .toggleStyle(.button)
                .help("Follow Playhead")
            }
            ToolbarItem {
                Toggle(isOn: Binding(get: { state.stripShowsBeats }, set: { state.showBeats = $0 })) {
                    Label("Show Beats", systemImage: "metronome")
                }
                .toggleStyle(.button)
                .disabled(!state.beatsAvailable)
                .help("Show Beats (⌘B)")
            }
            ToolbarItem {
                Picker("Time Orientation", selection: $state.orientation) {
                    Label("Horizontal Time", systemImage: "arrow.right").tag(TimeOrientation.horizontal)
                    Label("Vertical Time", systemImage: "arrow.down").tag(TimeOrientation.vertical)
                }
                .pickerStyle(.segmented)
                .help("Time orientation")
            }
        }
        .sheet(isPresented: Binding(get: { state.beatDialog != nil }, set: { if !$0 { state.beatDialog = nil } })) {
            switch state.beatDialog {
            case .subdivide: SubdivideDialog()
            case .musicXMLExport: ExportDialog()
            default: TimeSignatureDialog()
            }
        }
        .alert(state.errorTitle,
               isPresented: Binding(get: { state.errorMessage != nil },
                                    set: { if !$0 { state.errorMessage = nil } }),
               presenting: state.errorMessage) { _ in
            Button("OK") {}
        } message: { message in
            Text(message)
        }
    }
}

/// Navigator and main pane with a draggable divider; stacked (horizontal time) or side by side
/// (vertical time).
private struct MiddleSection: View {
    @Environment(AppState.self) private var state
    private let dividerThickness: CGFloat = 1
    private let hitThickness: CGFloat = 7

    var body: some View {
        GeometryReader { geo in
            let horizontal = state.orientation == .horizontal
            let total = horizontal ? geo.size.height : geo.size.width
            let nav = (max(total - dividerThickness, 0) * state.navigatorFraction).rounded()
            let layout = horizontal ? AnyLayout(VStackLayout(spacing: 0)) : AnyLayout(HStackLayout(spacing: 0))
            let spectrum = state.mainMode == .spectrogram && state.audio != nil
            layout {
                navigator(horizontal: horizontal)
                    .frame(width: horizontal ? nil : nav, height: horizontal ? nav : nil)
                    .reportFrame("navigator")
                divider(horizontal: horizontal, total: total)
                pane("main", background: .textBackgroundColor)
                    .overlay {
                        if state.audio == nil {
                            Text("Open an audio file (⌘O)").font(.title3).foregroundStyle(.secondary)
                        }
                    }
                    .overlay(alignment: horizontal ? .leading : .bottom) {
                        if spectrum { spectrumPane(horizontal: horizontal) }
                    }
                    .overlay(alignment: .topTrailing) {
                        if state.audio != nil { SpectrogramControls() }
                    }
            }
            .coordinateSpace(.named("middle"))
        }
    }

    /// Spectrogram mode: the spectrum pane over the main pane's left side (horizontal time) or
    /// bottom (vertical time) (milestone 9). The main pane keeps the navigator's time axis; the
    /// spectrum covers the start (horizontal) or end (vertical) of the visible range.
    @ViewBuilder
    private func spectrumPane(horizontal: Bool) -> some View {
        let t = SpectrumConstants.thickness
        let line = Rectangle().fill(Color(nsColor: .separatorColor))
        if horizontal {
            HStack(spacing: 0) {
                SpectrumView(state: state).frame(width: t).reportFrame("spectrum")
                line.frame(width: dividerThickness)
            }
        } else {
            VStack(spacing: 0) {
                line.frame(height: dividerThickness)
                SpectrumView(state: state).frame(height: t).reportFrame("spectrum")
            }
        }
    }

    private func pane(_ name: String, background: NSColor) -> some View {
        WaveformView(name: name, state: state, background: background)
            .reportFrame(name)
    }

    /// Navigator: the time-marker strip (top / left edge), the waveform, and the scrollbar along its
    /// time axis (bottom / right edge).
    private func navigator(horizontal: Bool) -> some View {
        let layout = horizontal ? AnyLayout(VStackLayout(spacing: 0)) : AnyLayout(HStackLayout(spacing: 0))
        let t = TimeScrollerView.thickness
        let ruler = horizontal ? rulerHorizontalThickness : rulerVerticalThickness(duration: state.duration, bars: state.widestBarNumber)
        return layout {
            WaveformView(name: "ruler", state: state, background: .underPageBackgroundColor, isRuler: true)
                .frame(width: horizontal ? nil : ruler, height: horizontal ? ruler : nil)
                .reportFrame("ruler")
            WaveformView(name: "navigator", state: state, background: .underPageBackgroundColor)
                .reportFrame("navigatorWaveform")
            TimeScrollerView(state: state, vertical: !horizontal)
                .id(horizontal)
                .frame(width: horizontal ? nil : t, height: horizontal ? t : nil)
                .reportFrame("scrollbar")
        }
    }

    private func divider(horizontal: Bool, total: CGFloat) -> some View {
        Rectangle()
            .fill(Color(nsColor: .separatorColor))
            .frame(width: horizontal ? nil : dividerThickness, height: horizontal ? dividerThickness : nil)
            .overlay {
                Color.clear
                    .frame(width: horizontal ? nil : hitThickness, height: horizontal ? hitThickness : nil)
                    .contentShape(Rectangle())
                    .pointerStyle(horizontal ? .rowResize : .columnResize)
                    .gesture(DragGesture(coordinateSpace: .named("middle")).onChanged { drag in
                        let pos = horizontal ? drag.location.y : drag.location.x
                        state.navigatorFraction = min(max(pos / max(total, 1), 0.05), 0.95)
                    })
            }
            .zIndex(1)
            .reportFrame("divider")
    }
}

/// Main pane mode dropdown and, in spectrogram mode, the harmonics dropdown and the grid control
/// to its left (milestone 13), and below them the window length slider (logarithmic, 10…500 ms)
/// with the progress indicator (milestone 8).
private struct SpectrogramControls: View {
    @Environment(AppState.self) private var state

    /// Slider position 0…1 ↔ window length 10…500 ms.
    static func ms(_ position: Double) -> Double {
        AppState.minWindowMs * pow(AppState.maxWindowMs / AppState.minWindowMs, position)
    }
    static func position(_ ms: Double) -> Double {
        log(ms / AppState.minWindowMs) / log(AppState.maxWindowMs / AppState.minWindowMs)
    }

    var body: some View {
        @Bindable var state = state
        VStack(alignment: .trailing, spacing: 6) {
            HStack(spacing: 8) {
                if state.mainMode == .spectrogram {
                    Picker("Harmonics", selection: $state.harmonics) {
                        ForEach(1...AppState.maxHarmonics, id: \.self) { Text("\($0)").tag($0) }
                    }
                    .frame(width: 130)
                    .help("Harmonics shown with the hover cell")
                    .reportFrame("harmonicsPicker")
                    GridControl()
                        .reportFrame("gridControl")
                }
                Picker("View", selection: $state.mainMode) {
                    Text("Waveform").tag(MainPaneMode.waveform)
                    Text("Spectrogram").tag(MainPaneMode.spectrogram)
                }
                .labelsHidden()
                .frame(width: 130)
                .help("Main pane view")
                .reportFrame("modePicker")
            }
            if state.mainMode == .spectrogram {
                HStack(spacing: 8) {
                Slider(value: Binding(get: { Self.position(state.windowLengthMs) }, set: { state.windowLengthMs = Self.ms($0) }),
                       in: 0...1)
                    .frame(width: 140)
                    .accessibilityLabel("Window length")
                    .help("Window length")
                    .reportFrame("windowSlider")
                Text(String(format: "%.1f ms", state.windowLengthMs))
                    .monospacedDigit()
                    .frame(width: 58, alignment: .trailing)
                    .reportFrame("windowReadout")
                ProgressView()
                    .controlSize(.small)
                    .opacity(state.spectrogramBusy ? 1 : 0)
                    .reportFrame("progress")
                }
            }
        }
        .padding(6)
        .background(.regularMaterial, in: RoundedRectangle(cornerRadius: 8))
        .padding(8)
        .reportFrame("spectrogramControls")
    }
}

private struct TransportPane: View {
    @Environment(AppState.self) private var state

    var body: some View {
        @Bindable var state = state
        HStack(spacing: 6) {
            Group {
                Button("Rewind and Play", systemImage: "backward.end.fill") { state.rewindAndPlay() }
                    .help("Rewind and Play (←)")
                Button(state.isPlaying ? "Stop" : "Play", systemImage: state.isPlaying ? "stop.fill" : "play.fill") {
                    state.playOrStop()
                }
                .help("Play or Stop (Space)")
                .accessibilityLabel("Play or Stop")
                Button("Play Again", systemImage: "arrow.counterclockwise") { state.playAgain() }
                    .help("Play Again (→)")
                Toggle(isOn: $state.loopEnabled) { Label("Loop", systemImage: "repeat") }
                    .toggleStyle(.button)
                    .help("Loop")
            }
            .labelStyle(.iconOnly)
            .buttonStyle(.borderless)
            .disabled(state.audio == nil)
            Text(formatTime(state.playhead))
                .monospacedDigit()
                .frame(width: 72, alignment: .leading)
                .padding(.leading, 6)
                .accessibilityLabel("Playhead")
            Text(state.transportSummary ?? " ")
                .monospacedDigit()
                .foregroundStyle(.secondary)
                .lineLimit(1)
                .truncationMode(.middle)
            Spacer(minLength: 0)
        }
        .padding(.horizontal, 12)
        .frame(height: 32)
        .frame(maxWidth: .infinity)
        .background(.bar)
        .reportFrame("transport")
    }
}

extension View {
    /// Records the view's frame (window content coordinates) in AppState for the state dump.
    func reportFrame(_ name: String) -> some View {
        onGeometryChange(for: CGRect.self) { $0.frame(in: .global) } action: { frame in
            AppState.shared.paneFrames[name] = frame
        }
        .onDisappear { AppState.shared.paneFrames[name] = nil }
    }
}

/// "Time signature..." of a beat: continue the inherited signature or change it here.
private struct TimeSignatureDialog: View {
    @Environment(AppState.self) private var state

    var body: some View {
        @Bindable var state = state
        VStack(alignment: .leading, spacing: 14) {
            Text("Time Signature").font(.headline)
            HStack(spacing: 8) {
                Picker("Mode", selection: $state.tsChange) {
                    Text("Continue").tag(false)
                    Text("Change").tag(true)
                }
                .labelsHidden()
                .frame(width: 110)
                .accessibilityLabel("Mode")
                TextField("Numerator", text: $state.tsNumerator)
                    .frame(width: 50)
                    .multilineTextAlignment(.trailing)
                    .accessibilityLabel("Numerator")
                Text("/")
                Picker("Denominator", selection: $state.tsDenominator) {
                    ForEach(timeSignatureDenominators, id: \.self) { Text("\($0)").tag($0) }
                }
                .labelsHidden()
                .frame(width: 70)
                .accessibilityLabel("Denominator")
            }
            HStack {
                Spacer()
                Button("Cancel") { state.answerTimeSignatureDialog(ok: false) }
                    .keyboardShortcut(.cancelAction)
                Button("OK") { state.answerTimeSignatureDialog(ok: true) }
                    .keyboardShortcut(.defaultAction)
                    .disabled(!state.tsDialogValid)
            }
        }
        .padding(20)
        .frame(width: 320)
        .interactiveDismissDisabled()
    }
}

/// "Subdivide...": each gap between neighbouring selected beats becomes n gaps.
private struct SubdivideDialog: View {
    @Environment(AppState.self) private var state

    var body: some View {
        @Bindable var state = state
        VStack(alignment: .leading, spacing: 14) {
            Text("Subdivide").font(.headline)
            HStack(spacing: 8) {
                Text("Split each gap into")
                TextField("Parts", text: $state.subdivideText)
                    .frame(width: 50)
                    .multilineTextAlignment(.trailing)
                    .accessibilityLabel("Parts")
                Text("parts")
            }
            Text(state.maxSubdivision >= 2 ? "2 … \(state.maxSubdivision)"
                                           : "The gaps are too short to subdivide.")
                .foregroundStyle(.secondary)
            HStack {
                Spacer()
                Button("Cancel") { state.answerSubdivideDialog(ok: false) }
                    .keyboardShortcut(.cancelAction)
                Button("OK") { state.answerSubdivideDialog(ok: true) }
                    .keyboardShortcut(.defaultAction)
                    .disabled(state.subdivideValue == nil)
            }
        }
        .padding(20)
        .frame(width: 320)
        .interactiveDismissDisabled()
    }
}

/// File → Export MusicXML… (milestone 17): clef and key, then OK opens the save panel.
private struct ExportDialog: View {
    @Environment(AppState.self) private var state

    var body: some View {
        @Bindable var state = state
        VStack(alignment: .leading, spacing: 14) {
            Text("Export MusicXML").font(.headline)
            Grid(alignment: .leading, horizontalSpacing: 10, verticalSpacing: 10) {
                GridRow {
                    Text("Clef:").gridColumnAlignment(.trailing)
                    Picker("Clef", selection: $state.exportClef) {
                        ForEach(ExportClef.allCases, id: \.self) { Text($0.title).tag($0) }
                    }
                    .labelsHidden()
                    .frame(width: 170, alignment: .leading)
                    .accessibilityLabel("Clef")
                }
                GridRow {
                    Text("Key:")
                    Picker("Key", selection: $state.exportFifths) {
                        ForEach(-7...7, id: \.self) { Text(ExportKey.title(fifths: $0)).tag($0) }
                    }
                    .labelsHidden()
                    .frame(width: 170, alignment: .leading)
                    .accessibilityLabel("Key")
                }
            }
            HStack {
                Spacer()
                Button("Cancel") { state.answerExportDialog(ok: false) }
                    .keyboardShortcut(.cancelAction)
                Button("OK") { state.answerExportDialog(ok: true) }
                    .keyboardShortcut(.defaultAction)
            }
        }
        .padding(20)
        .frame(width: 300)
        .interactiveDismissDisabled()
    }
}
