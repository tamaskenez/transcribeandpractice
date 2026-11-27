import AppKit

// Milestone 15: creating notes by dragging and editing pitches with the handles; milestone 16:
// time too. See the spec, "Creating notes by dragging" and "Editing notes with the handles".

/// The note being created by a drag: from `start` (at `startPos`) to `endPos`.
struct NoteCreation {
    var start: GridLoc
    var startPos: Rational, endPos: Rational
    var startPitch: Float, endPitch: Float
    /// The pointer was over a valid cell at the last update (a release adds the note).
    var valid = true

    func note(_ g: BeatGrid) -> Note {
        Note(start: start, startPitch: startPitch, end: g.loc(at: endPos), endPitch: endPitch)
    }
}

/// A handle drag on an existing note (milestone 15: pitches; milestone 16: also time): the note
/// is `original` moved by `offset` semitones and `move` beat positions (see `editedNote`).
struct HandleEdit {
    enum Kind: String { case start, middle, end }
    var note: Int
    /// The handle pressed (start or end: that point is dragged, also after a swap).
    var kind: Kind
    var original: Note
    var press: CGPoint
    /// The pointer's beat position at the press.
    var pressPos: Double
    /// The original start and end positions.
    var startPos: Rational, endPos: Rational
    /// The grid points (beat positions), taken at the press.
    var points: [Rational]
    var lastBeat: Rational
    /// Pitch offset in semitones.
    var offset = 0
    /// Time offset in beat positions: of the dragged point, or of the whole note (middle).
    var move = Rational(0, 1)

    /// Start and end positions after the move (ordered: a dragged point past the other swaps them).
    var positions: (start: Rational, end: Rational) {
        switch kind {
        case .middle: return (startPos + move, endPos + move)
        case .start: let a = startPos + move; return a < endPos ? (a, endPos) : (endPos, a)
        case .end: let b = endPos + move; return startPos < b ? (startPos, b) : (b, startPos)
        }
    }

    /// The dragged point's role now (`start` or `end`; the middle handle: `middle`).
    var draggedRole: Kind {
        switch kind {
        case .middle: return .middle
        case .start: return startPos + move < endPos ? .start : .end
        case .end: return startPos < endPos + move ? .end : .start
        }
    }

    /// The candidate nearest to `target` (ties: the smaller move from `from`).
    private static func nearest(_ cands: [Rational], to target: Double, from: Rational) -> Rational? {
        cands.min { a, b in
            let da = abs(a.doubleValue - target), db = abs(b.doubleValue - target)
            if abs(da - db) > 1e-12 { return da < db }
            return abs((a - from).doubleValue) < abs((b - from).doubleValue)
        }
    }

    /// The time move for a pointer offset `delta` (beat positions) from the press.
    func snappedMove(delta: Double) -> Rational {
        let zero = Rational(0, 1)
        switch kind {
        case .middle:
            // Offsets that put the start or the end on a grid point, and 0; the note within the beats.
            let lo = zero - startPos, hi = lastBeat - endPos
            let near = points.filter { abs($0.doubleValue - startPos.doubleValue - delta) <= 2 || abs($0.doubleValue - endPos.doubleValue - delta) <= 2 }
            // (lo and hi put the start on the first beat or the end on the last: grid points too.)
            let cands = (near.flatMap { [$0 - startPos, $0 - endPos] } + [zero, lo, hi]).filter { $0 >= lo && $0 <= hi }
            return HandleEdit.nearest(cands, to: delta, from: zero) ?? zero
        case .start, .end:
            let own = kind == .start ? startPos : endPos, other = kind == .start ? endPos : startPos
            let cands = (points + [own]).filter { $0 != other }
            return (HandleEdit.nearest(cands, to: own.doubleValue + delta, from: own) ?? own) - own
        }
    }
}

extension AppState {
    /// The note being edited as the drag has it: positions from `e.positions`, each point keeping
    /// its pitch, the pitches moved by `e.offset` (start handle: the dragged point's; end handle:
    /// likewise; middle: both).
    func editedNote(_ e: HandleEdit) -> Note? {
        guard let i = notes.firstIndex(where: { $0.id == e.note }) else { return nil }
        var n = notes[i]
        let g = beatGrid, o = Float(e.offset), orig = e.original
        let sp = orig.startPitch + (e.kind == .end ? 0 : o)
        let ep = orig.endPitch + (e.kind == .start ? 0 : o)
        let (a, b) = e.positions
        let swapped = e.kind != .middle && e.draggedRole != e.kind
        n.start = g.loc(at: a); n.end = g.loc(at: b)
        n.startPitch = swapped ? ep : sp
        n.endPitch = swapped ? sp : ep
        return n
    }

    func applyHandleEdit(_ e: HandleEdit) {
        guard let n = editedNote(e), let i = notes.firstIndex(where: { $0.id == e.note }), n != notes[i] else { return }
        notes[i] = n
    }
}

extension WaveformNSView {
    // MARK: Creating

    /// A press in a grid cell: a one-cell note at the cell's note.
    func startCreation(in cell: GridCell) {
        guard let state else { return }
        state.clearNoteSelection()
        let pitch = Float(cell.note)
        creation = NoteCreation(start: state.beatGrid.loc(at: cell.startPos), startPos: cell.startPos, endPos: cell.endPos,
                                startPitch: pitch, endPitch: pitch)
    }

    /// The pointer moved: the note ends at a valid cell's end (at or after its start), at the
    /// pointer's note; elsewhere it stays and is marked invalid.
    func trackCreation(at p: CGPoint) {
        guard var c = creation else { return }
        if !underSpectrum(p), let cell = gridCell(at: p), cell.startPos >= c.startPos {
            c.valid = true
            c.endPos = cell.endPos
            c.endPitch = Float(cell.note)
        } else {
            c.valid = false
        }
        creation = c
    }

    /// Release (`add`) or Escape: adds the note if it is valid.
    func finishCreation(add: Bool) {
        guard let c = creation, let state else { creation = nil; return }
        creation = nil
        if add, c.valid { state.addNote(c.note(state.beatGrid)) }
    }

    /// The note being created as drawn.
    func creationShape() -> NoteShape? {
        guard let state, let c = creation else { return nil }
        return shape(of: c.note(state.beatGrid))
    }

    /// The end handle of the note being created (at the middle of an ellipse).
    func creationHandle() -> (centre: CGPoint, diameter: CGFloat)? {
        guard let sh = creationShape() else { return nil }
        return (sh.isEllipse ? CGPoint(x: sh.ellipseBox.midX, y: sh.ellipseBox.midY) : sh.handleCentres[2], sh.width / 2)
    }

    // MARK: Editing with the handles

    /// The handle under the point and its kind (the only handle of a short note is the middle one).
    func handleKind(at p: CGPoint) -> (note: NoteShape, kind: HandleEdit.Kind)? {
        guard let sh = hoveredNote(at: p), let c = handle(at: p) else { return nil }
        let hs = sh.visibleHandles
        return (sh, hs.count == 1 ? .middle : c == hs[0] ? .start : c == hs[2] ? .end : .middle)
    }

    /// The pointer's beat position (clamped to the beats; fractional).
    func beatPosition(at p: CGPoint) -> Double {
        guard let state, let audio = state.audio, !state.beats.isEmpty, timeLength > 0 else { return 0 }
        let t = state.viewStart + Double(axisPosition(p) / timeLength) * state.viewLength
        let s = state.beats.map { Double($0.sample) / audio.sampleRate }
        guard s.count >= 2, t > s[0] else { return 0 }
        guard t < s[s.count - 1] else { return Double(s.count - 1) }
        let i = s.lastIndex { $0 <= t }!
        return Double(i) + (t - s[i]) / (s[i + 1] - s[i])
    }

    /// A press on a handle: selects only its note and starts the drag.
    func startHandleEdit(at p: CGPoint) -> Bool {
        guard let state, let (sh, kind) = handleKind(at: p), let (s0, e0) = state.beatGrid.span(sh.note) else { return false }
        state.selectOnlyNote(id: sh.note.id)
        let pts = gridPoints(barStarts: state.beatPositions.map(\.isBarStart), gridDenominator: state.gridDenominator)
        handleEdit = HandleEdit(note: sh.note.id, kind: kind, original: sh.note, press: p, pressPos: beatPosition(at: p),
                                startPos: s0, endPos: e0, points: pts, lastBeat: Rational(state.beats.count - 1, 1))
        return true
    }

    /// Pitch: whole semitones from the press along the pitch axis, kept so the moved pitches stay
    /// in range. Time: the snapped move for the pointer's offset in beat positions.
    func trackHandleEdit(at p: CGPoint) {
        guard var e = handleEdit, let state else { return }
        var o = Int(((crossFromLow(p) - crossFromLow(e.press)) / CGFloat(SpectrogramConstants.pointsPerSemitone)).rounded())
        let n = e.original
        let moved = (e.kind == .end ? [] : [n.startPitch]) + (e.kind == .start ? [] : [n.endPitch])
        let lo = Float(SpectrogramConstants.lowestNote), hi = Float(SpectrogramConstants.highestNote)
        if let mn = moved.min(), let mx = moved.max() {
            o = max(min(o, Int((hi - mx).rounded(.down))), Int((lo - mn).rounded(.up)))
        }
        let m = e.snappedMove(delta: beatPosition(at: p) - e.pressPos)
        guard o != e.offset || m != e.move else { return }
        e.offset = o
        e.move = m
        handleEdit = e
        state.applyHandleEdit(e)
    }

    /// Release: saves if anything changed; Escape (`restore`): back to the pitches at the press.
    func finishHandleEdit(restore: Bool) {
        guard var e = handleEdit, let state else { return }
        handleEdit = nil
        if restore {
            e.offset = 0
            e.move = Rational(0, 1)
            state.applyHandleEdit(e)
        } else if e.offset != 0 || e.move != Rational(0, 1) {
            state.saveSession()
        }
        needsDisplay = true
    }

    /// The note whose handles are drawn: the edited one during a handle drag, none while
    /// creating, else the hovered one.
    func handleNote() -> NoteShape? {
        if creation != nil { return nil }
        if let e = handleEdit {
            return state?.notes.first(where: { $0.id == e.note }).flatMap { shape(of: $0) }
        }
        return hoverPoint.flatMap { hoveredNote(at: $0) }
    }
}
