import AppKit
import Foundation
import UniformTypeIdentifiers

// Milestone 17: MusicXML export. See the spec, "MusicXML export".

enum ExportClef: String, CaseIterable {
    case treble, treble8vb, bass, bass8vb

    var title: String {
        switch self {
        case .treble: "Treble"
        case .treble8vb: "Treble 8va bassa"
        case .bass: "Bass"
        case .bass8vb: "Bass 8va bassa"
        }
    }
    var sign: String { self == .treble || self == .treble8vb ? "G" : "F" }
    var line: Int { sign == "G" ? 2 : 4 }
    var octaveChange: Int { self == .treble8vb || self == .bass8vb ? -1 : 0 }
}

enum ExportKey {
    /// Key signatures as major/minor pairs, from 7 flats (−7) to 7 sharps (7).
    static let titles = ["C♭/A♭m", "G♭/E♭m", "D♭/B♭m", "A♭/Fm", "E♭/Cm", "B♭/Gm", "F/Dm", "C/Am",
                         "G/Em", "D/Bm", "A/F♯m", "E/C♯m", "B/G♯m", "F♯/D♯m", "C♯/A♯m"]
    static func title(fifths: Int) -> String { titles[fifths + 7] }
}

struct MusicXMLError: LocalizedError {
    var errorDescription: String?
}

/// Writes the notes as a one-staff MusicXML 4.0 score (see the spec for the rules).
struct MusicXMLExporter {
    var beats: [Beat]
    var positions: [BeatPosition]
    var notes: [Note]
    var sampleRate: Double
    var clef: ExportClef
    var fifths: Int
    var title: String

    private typealias R = Rational
    private static let zero = Rational(0, 1)
    private static let quarter = BeatConstants.beatNote

    /// A bar: its beats (indices), its musical start (whole notes from the first beat) and length.
    private struct Bar {
        var number: Int
        var firstBeat: Int, endBeat: Int // endBeat: the next bar's first beat (or the beat count)
        var signature: TimeSignature
        var start: Rational, length: Rational
        var implicit: Bool
        /// Beat spans (musical, absolute), also past the last beat (rests fill them).
        var beatSpans: [(Rational, Rational)]
    }

    /// One written note, rest or grace note.
    private struct Element {
        var duration = Rational(0, 1) // actual, whole notes (0: grace)
        var type = "quarter", dots = 0
        var pitches: [Int] = [] // empty: a rest
        var measureRest = false
        var tieStart = false, tieStop = false
        var tuplet: (actual: Int, normal: Int)?
        var tupletStart = false, tupletStop = false
        var glissStart: [Int: Int] = [:] // pitch → glissando number
        var glissStop: Int?
        var grace = false
    }

    // MARK: Bars

    private func bars() -> (bars: [Bar], beatStart: [Rational], beatLength: [Rational]) {
        let n = beats.count
        // The effective signature of each bar number (a partial earliest bar: its signature).
        var barSig: [Int: TimeSignature] = [:]
        for p in positions where barSig[p.bar] == nil || p.isBarStart {
            barSig[p.bar] = p.effective ?? p.signature
        }
        func sigValue(_ s: TimeSignature) -> Rational { Rational(s.num, s.den) }
        func beatLen(_ b: Int, _ e: Rational) -> Rational { min(Self.quarter, e - Rational(b - 1, 1) * Self.quarter) }
        var start = [Rational](repeating: Self.zero, count: n)
        var len = [Rational](repeating: Self.zero, count: max(n - 1, 0))
        for i in 0..<max(n - 1, 0) {
            let p = positions[i]
            len[i] = beatLen(p.beatInBar, sigValue(barSig[p.bar]!))
            start[i + 1] = start[i] + len[i]
        }
        var out: [Bar] = []
        var i = 0
        while i < n - 1 {
            var j = i + 1
            while j < n, positions[j].bar == positions[i].bar { j += 1 }
            let p = positions[i]
            let sig = barSig[p.bar]!
            let e = sigValue(sig)
            let s0 = start[i]
            var spans: [(Rational, Rational)] = []
            var t = s0
            for b in p.beatInBar...max(sig.beatsPerBarOf(e), p.beatInBar) {
                let l = beatLen(b, e)
                guard l > Self.zero else { break }
                spans.append((t, t + l)); t = t + l
            }
            out.append(Bar(number: p.bar, firstBeat: i, endBeat: j, signature: sig, start: s0, length: t - s0,
                           implicit: p.beatInBar != 1, beatSpans: spans))
            i = j
        }
        return (out, start, len)
    }

    // MARK: Export

    func xml() throws -> String {
        let g = BeatGrid(beats)
        let (allBars, bStart, bLen) = bars()
        guard !allBars.isEmpty else { throw MusicXMLError(errorDescription: "There are no beats.") }
        func pos(_ l: GridLoc) -> Rational? {
            guard let p = g.position(l) else { return nil }
            let i = p.floor
            return i < bLen.count ? bStart[i] + l.tau * bLen[i] : bStart[i]
        }
        // Chords: notes with the same span; pitches rounded.
        struct Group { var start: Rational, end: Rational; var pitches: [Int]; var glides: [Int: Int]; var voice = 1 }
        var groups: [Group] = []
        for n in notes {
            guard let s = pos(n.start), let e = pos(n.end), s < e else { continue }
            let p0 = Int(n.startPitch.rounded()), p1 = Int(n.endPitch.rounded())
            if let k = groups.firstIndex(where: { $0.start == s && $0.end == e }) {
                if !groups[k].pitches.contains(p0) { groups[k].pitches.append(p0) }
                if p1 != p0 { groups[k].glides[p0] = p1 }
            } else {
                groups.append(Group(start: s, end: e, pitches: [p0], glides: p1 != p0 ? [p0: p1] : [:]))
            }
        }
        guard !groups.isEmpty else { throw MusicXMLError(errorDescription: "There are no notes.") }
        groups.sort { $0.start != $1.start ? $0.start < $1.start : $0.end < $1.end }
        var voiceEnds: [Rational] = []
        for k in groups.indices {
            groups[k].pitches.sort()
            if let v = voiceEnds.firstIndex(where: { $0 <= groups[k].start }) {
                groups[k].voice = v + 1; voiceEnds[v] = groups[k].end
            } else {
                voiceEnds.append(groups[k].end); groups[k].voice = voiceEnds.count
            }
        }
        let first = groups.map(\.start).min()!, last = groups.map(\.end).max()!
        guard let b0 = allBars.lastIndex(where: { $0.start <= first }),
              let b1 = allBars.firstIndex(where: { $0.start + $0.length >= last }) else {
            throw MusicXMLError(errorDescription: "The notes are outside the bars.")
        }
        let bars = Array(allBars[b0...b1])

        // Elements per bar and voice.
        var measures: [(bar: Bar, voices: [(Int, [Element])])] = []
        for bar in bars {
            let ms = bar.start, me = bar.start + bar.length
            var voices: [(Int, [Element])] = []
            for v in 1...max(voiceEnds.count, 1) {
                let gs = groups.filter { $0.voice == v && $0.start < me && $0.end > ms }
                if gs.isEmpty {
                    if v == 1 {
                        var r = Element(); r.duration = bar.length; r.measureRest = true
                        voices.append((1, [r]))
                    }
                    continue
                }
                voices.append((v, try voiceElements(gs.map { ($0.start, $0.end, $0.pitches, $0.glides) }, bar: bar)))
            }
            measures.append((bar, voices))
        }

        // Divisions per quarter: the common denominator of all durations.
        var div = 1
        for m in measures {
            for d in [m.bar.length] + m.voices.flatMap({ $0.1.map(\.duration) }) {
                let q = d / Self.quarter
                div = div / Rational.gcd(div, q.den) * q.den
            }
        }
        func divs(_ d: Rational) -> Int { let q = d / Self.quarter * Rational(div, 1); return q.num / q.den }

        var out = """
        <?xml version="1.0" encoding="UTF-8" standalone="no"?>
        <!DOCTYPE score-partwise PUBLIC "-//Recordare//DTD MusicXML 4.0 Partwise//EN" "http://www.musicxml.org/dtds/partwise.dtd">
        <score-partwise version="4.0">
          <work><work-title>\(escape(title))</work-title></work>
          <part-list><score-part id="P1"><part-name>Notes</part-name></score-part></part-list>
          <part id="P1">

        """
        var lastSig: TimeSignature?
        for (k, m) in measures.enumerated() {
            let bar = m.bar
            out += "    <measure number=\"\(bar.number)\"\(bar.implicit ? " implicit=\"yes\"" : "")>\n"
            var attrs = ""
            if k == 0 {
                attrs += "<divisions>\(div)</divisions><key><fifths>\(fifths)</fifths></key>"
            }
            if lastSig != bar.signature {
                attrs += "<time><beats>\(bar.signature.num)</beats><beat-type>\(bar.signature.den)</beat-type></time>"
                lastSig = bar.signature
            }
            if k == 0 {
                attrs += "<clef><sign>\(clef.sign)</sign><line>\(clef.line)</line>"
                    + (clef.octaveChange != 0 ? "<clef-octave-change>\(clef.octaveChange)</clef-octave-change>" : "") + "</clef>"
            }
            if !attrs.isEmpty { out += "      <attributes>\(attrs)</attributes>\n" }
            if let bpm = tempo(bar, bStart) { out += "      <sound tempo=\"\(String(format: "%.1f", bpm))\"/>\n" }
            let multi = m.voices.count > 1
            for (vi, (v, els)) in m.voices.enumerated() {
                if vi > 0 { out += "      <backup><duration>\(divs(bar.length))</duration></backup>\n" }
                for e in els { out += noteXML(e, voice: v, stem: multi ? (v == 1 ? "up" : "down") : nil, divs: divs) }
            }
            out += "    </measure>\n"
        }
        out += "  </part>\n</score-partwise>\n"
        return out
    }

    /// Playback tempo of a bar: its beats' average quarter note (only the beats that exist).
    private func tempo(_ bar: Bar, _ bStart: [Rational]) -> Double? {
        let last = min(bar.endBeat, beats.count - 1)
        guard last > bar.firstBeat else { return nil }
        let secs = Double(beats[last].sample - beats[bar.firstBeat].sample) / sampleRate
        let quarters = ((bStart[last] - bStart[bar.firstBeat]) / Self.quarter).doubleValue
        guard secs > 0, quarters > 0 else { return nil }
        return 60 * quarters / secs
    }

    // MARK: One voice in one bar

    private func voiceElements(_ gs: [(Rational, Rational, [Int], [Int: Int])], bar: Bar) throws -> [Element] {
        let ms = bar.start, me = bar.start + bar.length
        // Segments: (start, end, pitches (empty: rest), glides, continues from before, continues after).
        var segs: [(Rational, Rational, [Int], [Int: Int], Bool, Bool)] = []
        var t = ms
        for (s, e, ps, gl) in gs.sorted(by: { $0.0 < $1.0 }) {
            let a = max(s, ms), z = min(e, me)
            if a > t { segs.append((t, a, [], [:], false, false)) }
            segs.append((a, z, ps, gl, s < ms, e > me))
            t = z
        }
        if t < me { segs.append((t, me, [], [:], false, false)) }

        // Tuplet beats: the common denominator of the boundaries inside each beat.
        let spans = bar.beatSpans
        var tuplet: [(m: Int, n: Int, d: Int)?] = []
        for (b0, b1) in spans {
            var d = 1
            for x in segs.flatMap({ [$0.0, $0.1] }) where x > b0 && x < b1 {
                let f = (x - b0) / (b1 - b0)
                d = d / Rational.gcd(d, f.den) * f.den
            }
            var m = d
            while m % 2 == 0 { m /= 2 }
            if m == 1 { tuplet.append(nil); continue }
            var n = 1
            while n * 2 < m { n *= 2 }
            tuplet.append((m, n, d))
        }
        func beatIndex(_ x: Rational) -> Int { spans.lastIndex { $0.0 <= x } ?? 0 }

        var out: [Element] = []
        for (a, z, ps, gl, contBefore, contAfter) in segs {
            var cur = a
            var pieces: [Element] = []
            while cur < z {
                let j = beatIndex(cur)
                let (b0, b1) = spans[j]
                var pe: Rational
                if tuplet[j] != nil || cur != b0 {
                    pe = min(z, b1)
                } else {
                    pe = cur
                    var k = j
                    while k < spans.count, tuplet[k] == nil, spans[k].0 < z {
                        if z >= spans[k].1 { pe = spans[k].1; k += 1 } else { pe = z; break }
                    }
                }
                if let tp = tuplet[j], pe <= b1 {
                    let unit = (b1 - b0) / Rational(tp.d, 1)
                    let written = (pe - cur) / unit * ((b1 - b0) / Rational(tp.d / tp.m * tp.n, 1))
                    for (dur, type, dots) in try decompose(written) {
                        var e = Element(); e.duration = dur * Rational(tp.n, tp.m); e.type = type; e.dots = dots
                        e.tuplet = (tp.m, tp.n); pieces.append(e)
                    }
                } else {
                    for (dur, type, dots) in try decompose(pe - cur) {
                        var e = Element(); e.duration = dur; e.type = type; e.dots = dots; pieces.append(e)
                    }
                }
                cur = pe
            }
            for k in pieces.indices {
                pieces[k].pitches = ps
                if !ps.isEmpty {
                    pieces[k].tieStop = k > 0 || contBefore
                    pieces[k].tieStart = k < pieces.count - 1 || contAfter
                }
            }
            if !ps.isEmpty, !contAfter, !gl.isEmpty, !pieces.isEmpty {
                var number = 1
                for p in ps where gl[p] != nil { pieces[pieces.count - 1].glissStart[p] = number; number += 1 }
            }
            out += pieces
            if !ps.isEmpty, !contAfter {
                var number = 1
                for p in ps { if let q = gl[p] {
                    var gr = Element(); gr.grace = true; gr.type = "eighth"; gr.pitches = [q]; gr.glissStop = number
                    out.append(gr); number += 1
                } }
            }
        }
        // Tuplet brackets: from the first to the last element in each tuplet beat.
        var t0 = ms
        var firstIn: [Int: Int] = [:], lastIn: [Int: Int] = [:]
        for (k, e) in out.enumerated() where !e.grace {
            let j = beatIndex(t0)
            if tuplet[j] != nil { if firstIn[j] == nil { firstIn[j] = k }; lastIn[j] = k }
            t0 = t0 + e.duration
        }
        for k in firstIn.values { out[k].tupletStart = true }
        for k in lastIn.values { out[k].tupletStop = true }
        return out
    }

    /// A duration with power-of-two denominator as written values (largest first; dotted and
    /// double-dotted where they fit): (duration, type, dots).
    private func decompose(_ d: Rational) throws -> [(Rational, String, Int)] {
        var rem = d
        var out: [(Rational, String, Int)] = []
        while rem > Self.zero {
            var v = Rational(1, 1)
            while v > rem { v = v / Rational(2, 1) }
            guard let type = Self.typeNames[v.den] else {
                throw MusicXMLError(errorDescription: "A note is too short to write (\(d) of a whole note).")
            }
            let dbl = v * Rational(7, 4), dot = v * Rational(3, 2)
            let (dur, dots) = dbl <= rem && Self.typeNames[v.den * 4] != nil ? (dbl, 2)
                : dot <= rem && Self.typeNames[v.den * 2] != nil ? (dot, 1) : (v, 0)
            out.append((dur, type, dots))
            rem = rem - dur
        }
        return out
    }

    private static let typeNames: [Int: String] = [1: "whole", 2: "half", 4: "quarter", 8: "eighth", 16: "16th", 32: "32nd",
                                                   64: "64th", 128: "128th", 256: "256th", 512: "512th", 1024: "1024th"]

    // MARK: XML

    private func noteXML(_ e: Element, voice: Int, stem: String?, divs: (Rational) -> Int) -> String {
        if e.measureRest {
            return "      <note><rest measure=\"yes\"/><duration>\(divs(e.duration))</duration><voice>\(voice)</voice></note>\n"
        }
        var s = ""
        let chord = e.pitches.isEmpty ? [nil] : e.pitches.map { Optional($0) }
        for (k, p) in chord.enumerated() {
            var x = "<note>"
            if e.grace { x += "<grace slash=\"no\"/>" }
            if k > 0 { x += "<chord/>" }
            if let p { x += pitchXML(p) } else { x += "<rest/>" }
            if !e.grace { x += "<duration>\(divs(e.duration))</duration>" }
            if e.tieStop { x += "<tie type=\"stop\"/>" }
            if e.tieStart { x += "<tie type=\"start\"/>" }
            x += "<voice>\(voice)</voice><type>\(e.type)</type>" + String(repeating: "<dot/>", count: e.dots)
            if let t = e.tuplet {
                x += "<time-modification><actual-notes>\(t.actual)</actual-notes><normal-notes>\(t.normal)</normal-notes></time-modification>"
            }
            if let stem, p != nil { x += "<stem>\(stem)</stem>" }
            var nots = ""
            if e.tieStop { nots += "<tied type=\"stop\"/>" }
            if e.tieStart { nots += "<tied type=\"start\"/>" }
            if k == 0, e.tupletStart { nots += "<tuplet type=\"start\" bracket=\"yes\"/>" }
            if k == 0, e.tupletStop { nots += "<tuplet type=\"stop\"/>" }
            if let p, let n = e.glissStart[p] { nots += "<slide type=\"start\" line-type=\"solid\" number=\"\(n)\"/>" }
            if let n = e.glissStop { nots += "<slide type=\"stop\" line-type=\"solid\" number=\"\(n)\"/>" }
            if !nots.isEmpty { x += "<notations>\(nots)</notations>" }
            s += "      " + x + "</note>\n"
        }
        return s
    }

    private func pitchXML(_ midi: Int) -> String {
        let sharps = [("C", 0), ("C", 1), ("D", 0), ("D", 1), ("E", 0), ("F", 0), ("F", 1), ("G", 0), ("G", 1), ("A", 0), ("A", 1), ("B", 0)]
        let flats = [("C", 0), ("D", -1), ("D", 0), ("E", -1), ("E", 0), ("F", 0), ("G", -1), ("G", 0), ("A", -1), ("A", 0), ("B", -1), ("B", 0)]
        let pc = ((midi % 12) + 12) % 12
        let (step, alter) = (fifths < 0 ? flats : sharps)[pc]
        let octave = midi / 12 - 1
        return "<pitch><step>\(step)</step>" + (alter != 0 ? "<alter>\(alter)</alter>" : "") + "<octave>\(octave)</octave></pitch>"
    }

    private func escape(_ s: String) -> String {
        s.replacingOccurrences(of: "&", with: "&amp;").replacingOccurrences(of: "<", with: "&lt;").replacingOccurrences(of: ">", with: "&gt;")
    }
}

private extension TimeSignature {
    /// Beats per bar of a bar length.
    func beatsPerBarOf(_ e: Rational) -> Int { max((e / BeatConstants.beatNote).ceil, 1) }
}


extension AppState {
    var canExportMusicXML: Bool { audio != nil && !notes.isEmpty }

    /// File → Export MusicXML…: the dialog.
    func openExportDialog() {
        guard canExportMusicXML, beatDialog == nil else { return }
        beatDialog = .musicXMLExport
    }

    /// OK: the save panel; Cancel: nothing.
    func answerExportDialog(ok: Bool) {
        beatDialog = nil
        guard ok, let audio else { return }
        let panel = NSSavePanel()
        panel.allowedContentTypes = [UTType(filenameExtension: "musicxml") ?? .xml]
        panel.directoryURL = audio.url.deletingLastPathComponent()
        panel.nameFieldStringValue = audio.url.deletingPathExtension().lastPathComponent + ".musicxml"
        panel.canCreateDirectories = true
        exportSavePanel = panel
        let done: (NSApplication.ModalResponse) -> Void = { [self] r in
            exportSavePanel = nil
            if r == .OK, let url = panel.url { exportMusicXML(to: url) }
        }
        // As a sheet of the main window once the dialog's sheet is gone.
        func present(_ tries: Int) {
            guard let w = NSApp.windows.first(where: { $0.isVisible && $0.sheetParent == nil && $0.className != "NSStatusBarWindow" })
            else { panel.begin(completionHandler: done); return }
            if w.attachedSheet != nil, tries > 0 {
                DispatchQueue.main.asyncAfter(deadline: .now() + 0.05) { present(tries - 1) }
            } else {
                panel.beginSheetModal(for: w, completionHandler: done)
            }
        }
        DispatchQueue.main.async { present(40) }
    }

    /// Writes the notes with the current clef and key; an alert if that fails.
    func exportMusicXML(to url: URL, clef: ExportClef? = nil, fifths: Int? = nil) {
        guard let audio else { return }
        do {
            let x = MusicXMLExporter(beats: beats, positions: beatPositions, notes: notes, sampleRate: audio.sampleRate,
                                     clef: clef ?? exportClef, fifths: fifths ?? exportFifths, title: audio.url.lastPathComponent)
            try x.xml().write(to: url, atomically: true, encoding: .utf8)
        } catch {
            errorTitle = "Could not export"
            errorMessage = "“\(url.lastPathComponent)”: \(error.localizedDescription)"
        }
    }
}
