# Prototype Application Milestones

## 1. Skeleton + Load

An empty GUI application, except File -> Open to load an audio file.
When loaded, some basic information is displayed about the file.

Status: `done`

Acceptance criteria:

Test audio is generated for the purpose (sine tones with known frequency, amplitude and duration):
mono and stereo; 44.1 and 48 kHz; WAV (16- and 24-bit), AIFF, CAF, MP3, AAC/M4A, ALAC, FLAC. Plus
invalid files: a text file renamed to `.wav`, and a damaged M4A (cut inside its index).
(Originally a truncated WAV; changed during implementation because AVFoundation loads the part of a
truncated WAV that is there, see Decisions in prototype_app_spec.md.)

1. A single command-line script builds the `.app` bundle without errors.
   Verified by: running the script (exit code 0, the bundle exists).
2. On launch, the app shows one window with the title "Transcribe and Practice" and the hint
   "Open an audio file (⌘O)".
   Verified by: snapshot and state dump.
3. The main menu has File → Open… with the shortcut ⌘O.
   Verified by: menu structure in the state dump. That the open dialog appears and accepts only
   audio files is checked by hand during review, because driving the real menu and dialog would
   need Accessibility permission.
4. Each valid test file loads, and the info display shows its file name, duration, sample rate,
   channel count, frame count, and per-channel peak and RMS levels.
   Verified by: state dump compared to the generator's expected values. Sample rate and channel
   count must match exactly. Frame count and duration must match exactly for lossless formats, and
   within 0.1 s for lossy ones (encoder padding). Peak and RMS must be within 0.1 dB for lossless
   formats and 1 dB for lossy ones. A snapshot is also checked for one file.
5. The decoded audio is held in memory as 32-bit float, with all channels at the file's sample rate.
   Verified by: buffer format reported in the state dump (sample type, channels, sample rate,
   frames) for each valid test file.
6. Opening a second file replaces the first; the window title shows the new file's name.
   Verified by: opening two files in sequence and checking the state dump.
7. Opening an invalid file shows an alert with the reason, and the previously loaded file stays
   loaded and displayed.
   Verified by: opening a valid file and then each invalid file, and checking the alert text and
   loaded file in the state dump.

Verification results (`python3 prototype/verify/verify_m1.py`): 28/28 checks passed.

1. Build script: exit code 0, bundle created.
2. Empty launch: one window, title "Transcribe and Practice", hint shown (snapshot checked).
3. File → Open… with ⌘O present. The open dialog itself still needs a manual check.
4. All 11 valid files (WAV 16/24-bit, AIFF, CAF float, ALAC, FLAC ×2, AAC ×2, MP3 ×2; mono and
   stereo; 44.1 and 48 kHz) load with correct values. Lossless: exact frame counts, levels
   within 0.1 dB. Lossy: within the tolerances. Snapshot checked for one file.
5. All 11 decoded buffers: float32, non-interleaved, all channels, native sample rate.
6. Opening a second file replaces the first; the title shows its name.
7. `not_audio.wav` and `damaged.m4a` show an alert; the previous file stays loaded.

## 2. Subwindows, waveform display

- Split main window into subwindows (panes): toolbar and transport panes on the top and bottom
- The middle section has 2 modes: horizontal and vertical orientation (of time axis)
- In both modes, the middle section is split into two:
  - a navigation window (which is a waveform display)
  - main analysis window
- In horizontal time mode the middle section is split into a top, navigation pane and a bottom main pane
- In vertical time mode it's split into a left, navigation pane, and a right, main pane
- For now both in the navigation and main window we display a mono waveform mix

Status: `done`

Acceptance criteria:

Test audio, in addition to the milestone 1 set: a mono 1 Hz sine (amplitude 0.8, 4 s), and a
stereo file whose left channel is the same sine and whose right channel is a constant 0.4, so the
mono mix is 0.4·sin + 0.2. At this frequency the point-sampled waveform is a smooth, recognizable
curve.

Waveform reference: a Python script computes the expected polyline from the generated signal,
using the same rule as the app (column i of n maps to sample position i·(frames−1)/(n−1), linear
interpolation, mono mix = channel average, ±1.0 = pane edges).

1. Both builds (`build.sh` and CMake) still build the app without errors.
   Verified by: running both (exit code 0, bundle exists).
2. Horizontal layout: native toolbar with the orientation toggle, navigator pane above the main
   pane with a divider between them, transport pane at the bottom. The navigator takes about 20%
   (±2%) of the middle section at launch.
   Verified by: pane frames and toolbar items in the state dump (order, no overlap, ratio), and a
   screenshot of the real window, inspected visually.
3. Vertical layout: navigator on the left, main pane on the right, same 20% default.
   Verified by: as criterion 2, with `--orientation=vertical`.
4. The View menu has Horizontal Time (⌘1) and Vertical Time (⌘2), and the toolbar toggle reflects
   the current orientation.
   Verified by: menu structure and toolbar state in the state dump. Clicking the toggle, using the
   menu items and dragging the divider are checked by hand during review (driving real input would
   need Accessibility permission).
5. The orientation is remembered across launches.
   Verified by: launching with `--orientation=vertical`, quitting, relaunching without the option
   and checking the dump; then the same back to horizontal.
6. Both panes show the mono mix of the whole file as specified, in both orientations.
   Verified by: polyline points from the state dump compared to the Python reference for both test
   files, both panes and both orientations (within 0.5 px).
7. The waveforms look right on screen.
   Verified by: screenshots of both test files in both orientations, inspected visually (a sine
   running to the right / downwards, the stereo one offset by +0.2).
8. With no file loaded, the panes are present and empty, and the main pane shows the hint.
   Verified by: state dump (no waveform points, hint present) and a screenshot.
9. The transport pane shows the one-line file summary; opening a second file replaces the waveform
   and the summary.
   Verified by: state dump after opening two files in sequence.
10. Milestone 1 behavior still holds (loading all formats, file info values, error alerts).
    Verified by: `verify_m1.py`, adapted to the moved info display.

Prerequisite: Screen Recording permission for the terminal running the verification (for
`screencapture -l`).

Verification results (`python3 prototype/verify/verify_m2.py`): 21/21 checks passed; screenshots in
`prototype/verify/out/m2/` inspected.

1. `build.sh` and the CMake (Ninja) build both exit 0 and create the bundle.
2. Horizontal layout correct for both files: panes stacked, full width, navigator 20%, toolbar
   toggle present and selected. Screenshots show toolbar, navigator, main pane, transport strip.
3. Vertical layout correct for both files, same checks. Screenshots show navigator left, main
   right.
4. View menu: Horizontal Time ⌘1, Vertical Time ⌘2. Clicking the toggle, the menu items and
   dragging the divider still need a manual check.
5. Default horizontal; vertical and horizontal each remembered across a relaunch.
6. Navigator and main polylines match the reference for both files in both orientations (8
   comparisons, within 0.5 px).
7. Screenshots: a 4-period sine running right / downwards; the stereo file offset by +0.2;
   positive amplitude up (horizontal) and right (vertical).
8. No file: both panes present and empty, hint in the main pane.
9. After opening two files: summary "wave_stereo.wav · 0:04.000 (4.000 s) · 44.100 Hz ·
   2 (stereo)" and the stereo waveform.
10. `verify_m1.py`: 28/28 passed.

## 3. Basic navigation

- Zoom, pan, selection

Status: `done`

Acceptance criteria:

Test audio: the milestone 2 files (mono and stereo 1 Hz sines, 4 s). Input handling is verified
with synthetic events: a driver script posts real mouse, scroll and (if possible) magnify events
to the window with Quartz `CGEventPost`, then asks the running app (`--commands`) for a state dump
or screenshot. This needs Accessibility permission for the terminal. Positions are computed from
the pane frames in the dump. Tolerances: times within the duration of 1 point at the current
scale; polylines within 0.5 px. Each input criterion is checked in both orientations.

1. `build.sh` and the CMake build succeed; `verify_m1.py` and `verify_m2.py` still pass. (CLI)
2. Toolbar contains Zoom Out Full, Zoom to Selection, the selection indicator and the orientation
   toggle. After load: whole file shown, no selection, indicator `–`, both zoom buttons disabled.
   (dump)
3. `--view=1.0,2.0`: navigator and main polylines match the reference for that range (each point
   i of a pane with time-axis length L at time 1.0 + i/L s, interpolated). Scrollbar knob at
   25% with proportion 25%; Zoom Out Full enabled. Screenshot shows a quarter period of the sine
   in both panes and the scrollbar along the navigator's time axis (bottom / right edge). (dump +
   screenshot)
4. Limits via hooks: `--view=1.0,1.0002` gives a 100 ms range centered at 1.0001; `--view=-1,10`
   gives −0.05–4.05 (whole file plus margins); `--view=3.5,4.5` gives 3.05–4.05;
   `--view=-0.5,0.5` gives −0.05–0.95, with no waveform points before the file start. (dump +
   screenshot)
5. Plain drag in the main pane from 25% to 75% of the time axis selects 1.0–3.0 s (full view);
   reverse drag gives the same; a drag in the navigator selects likewise; a drag that leaves the
   pane is limited to the visible range. Indicator shows `0:01.000 – 0:03.000 (0:02.000)`, Zoom to
   Selection enabled. Screenshot shows the band in both panes. (synthetic events + dump +
   screenshot)
6. Shift-click at 90% with selection 1.0–3.0 gives 1.0–3.6; shift-click at 10% then gives
   0.4–3.6; shift-drag with no selection acts as a plain drag. (synthetic events + dump)
7. A click without drag clears the selection; Escape clears it. (synthetic events + dump)
8. Scrolling along the time axis while zoomed to 1.0–2.0 pans by the scrolled distance (pixel
   scroll events); it stops 50 ms beyond the file's ends. Horizontal mode: both axes pan; vertical mode:
   only the vertical axis. (synthetic events + dump)
9. ⌘ + scroll along the time axis zooms time in/out around the pointer: the time under the
   pointer stays put; zooming stops at 100 ms and at the whole file plus margins; the amplitude
   zoom doesn't change. (synthetic events + dump)
10. Pinch zooms around the pointer. (synthetic magnify events if macOS accepts them; otherwise
    manual check)
11. Option-drag and middle-button drag pan: the time under the press point ends up under the
    release point; panning stops 50 ms beyond the file's ends. (synthetic events + dump)
12. Dragging the scrollbar knob pans proportionally; clicking the track pans. (synthetic events +
    dump)
13. Zoom to Selection (with selection 1.0–3.0) shows 1.0–3.0; then Zoom Out Full shows the whole
    file plus margins. Buttons pressed via the Accessibility API. (dump)
14. Resizing the window, dragging the divider and switching orientation keep the visible range and
    the selection. (synthetic events / hooks + dump) This also covers the divider drag left to a
    manual check in milestone 2.
15. Opening a second file while zoomed and with a selection shows the whole new file (plus
    margins) with no selection. (hooks + dump)
16. (review) ⌘ + scroll across the time axis zooms amplitude: 100 points = +8.7 dB, the time view
    doesn't change, limited to 0–60 dB. At +20 dB both polylines match the reference ×10
    (screenshot). Zoom Out Full and opening a file reset it to 0 dB. (synthetic events + dump +
    screenshot)
17. (review) Cursor, after moving the pointer over the main pane with selection 1–3 s: the
    resize arrow along the time axis on both edges and 3 points from an edge, an open hand
    inside, the arrow outside. (synthetic events + dump of the app's current cursor)
18. (review) Dragging the end edge 75%→90% gives 1–3.6; the start edge 25%→10% then gives
    0.4–3.6; dragging an edge past the other flips the selection. Dragging inside moves it
    (1–3 → 1.4–3.4), stops at the file end, works in the navigator too; a click inside still
    clears it. (synthetic events + dump)

Verification results (`python3 verify/verify_m3.py`, 37/37 checks passed):

1. `verify_m2.py` (including `build.sh`, the CMake build and `verify_m1.py`) and `verify_m1.py`
   pass.
2. Toolbar items: Zoom Out Full, Zoom to Selection, the selection indicator, Time Orientation.
   After load: 0–4 s, no selection, `–`, both buttons disabled (dump and AXEnabled).
3. `--view=1,2`: polylines within 0.5 px in both panes, both orientations. Scrollbar legacy style,
   at the navigator's bottom / right edge, proportion 0.25, knob at 25%. Screenshots
   (`c3_*.png`) show a quarter period in both panes.
4. Limits: 0.9996–1.0006, 0–4, 3–4.
5–12. Passed in both orientations with synthetic events, including pinch (no manual check
   needed). Screenshots `in_*_selection.png` show the band in both panes.
13. Buttons pressed via the Accessibility API: 1–3 s, then 0–4 s; Zoom Out Full disabled again.
14. Resize to 800×600, divider drag (navigator fraction 0.2 → ~0.3) and orientation switch keep
    1–2 s and selection 1.2–1.5. This also covers the divider drag left to a manual check in
    milestone 2.
15. Opening `wave_stereo.wav` while zoomed with a selection shows 0–4 s, no selection.

Not checked automatically: clicking the orientation toggle and the View menu items (unchanged
since milestone 2), and how gestures feel on a real trackpad and mouse (zoom and scroll rates).

Review changes (2026-11-17): maximum zoom 100 ms instead of 1 ms; the visible range may extend
50 ms (half the maximum zoom) beyond both ends of the file, and fully zoomed out shows −50 ms …
end + 50 ms. Criteria 2–4, 8, 9, 11–13, 15 adjusted accordingly. Re-verified: `verify_m3.py`
40/40 passed (new: the margin check in criterion 3/4, with screenshots `c3b_*.png`).

Review changes 2 (2026-11-17): amplitude zoom with ⌘ + scroll across the time axis (time zoom
only along it; pinch stays time zoom); selection edges and the whole selection can be dragged,
with matching cursors; files longer than 2³⁰ − 1 frames get a clear error (see Loading audio
files). Criteria 9 adjusted, 16–18 added. Margins: already drawn with only the zero axis line
(criterion 4); see the encoder-padding note in Decisions. Re-verified: `verify_m3.py` 54/54
passed.

## 4. Playback

- We maintain a playhead, which can be set by the user but also advanced by the actual playback:
  each buffer sent to the audio output sets the playhead to the start of the last buffer. Ideally
  the buffer size is around 30-50 ms. If the display frequency is available, set the buffer size
  to the multiply of the display frequency so it falls in the said range.
- We maintain also last playback start position and loop-enabled flag
- The user actions that affect playback:
  - starting a selection or clearing it stops playback and puts the playhead at the beginning of the
    selection or where the user clicked to clear the selection
  - the "play-or-stop" action starts playing where the playhead is, or if it's already playing,
    stops playback
  - the "rewind-and-play" action sets the playhead to the start of selection (or the last clear-selection
    location) and starts playing
  - the "play-again" action starts playing from where the last playback started
  - if there's no selection, the playback automatically stops at the end of file and playhead
    rewinds to start of file
  - if there's a selection but loop is not enabled, the playback stops at selection end and rewinds
    to selection begin
  - if there's a selection and loop is enabled, the playback continues where selection begin
  - the user actions are bound to these keys:
    SPACE: "play-or-stop"
    LEFT-ARROW: "rewind-and-play"
    RIGHT-ARROW: "play-again"
  - the transport pane has 3 buttons corresponding to these actions, a loop-enable button and also
    displays the position of the playhead

Status: `done`

Acceptance criteria:

Test audio: a 10 s stereo 44.1 kHz float WAV of seeded white noise (left and right different) at
−12 dBFS, so any rendered sample range can be located exactly; plus the milestone 2 sine for
screenshots. Output content is checked from the `record` hook (what the source node renders);
timing from state dumps taken every ~100 ms while playing. Sound is audible during the tests.
Key presses, clicks and drags use the milestone 3 synthetic-event driver; buttons are pressed via
Accessibility. Each check runs in horizontal mode; the mouse and display checks also in vertical.

1. Builds; `verify_m1.py`, `verify_m2.py`, `verify_m3.py` still pass. (CLI)
2. Transport pane shows rewind-and-play, play-or-stop, play-again, loop and the playhead
   position `0:00.000` after load; toolbar shows the follow button; loop and follow off. (dump +
   AX + screenshot)
3. I/O buffer: duration within 30–50 ms and a multiple of the display refresh period (within one
   sample); one playhead update per buffer. (dump)
4. Play-or-stop from playhead 1.0 s: the rendered audio equals the file's samples from 1.0 s on,
   both channels (sample-exact); the playhead advances at real-time rate (slope 1 ± 2%) and lags
   the rendered position by the reported latency (± one buffer). Space stops it; the playhead
   stays (within one buffer + latency of the stop time). (record + dumps + synthetic keys)
5. No selection: playback from 9.5 s stops by itself at the file end; playhead back at 0;
   rendered audio ends with the last sample. (record + dumps)
6. Selection 2–3 s, loop off, playing from 2.0: stops at 3.0 s, playhead at 3.0 (review change;
   was: back at 2.0); rendered audio = samples 2.0–3.0 exactly. (record + dumps)
7. Selection 2–3 s, loop on: after 2.5 s of playback the rendered audio is 2.0–3.0, 2.0–3.0,
   2.0–2.5 with no gap or repeated sample at the joins. (record)
8. Selection 2–3 s, loop off: playback that doesn't start at the selection start continues
   through the selection end to the file end: (a) start at 2.0, stop at ~2.5, continue (Space);
   (b) start at 4.0 (outside). Playback started at 2.0 still stops at the selection end after the
   selection was moved during playback to 2.5–3.5 (stops at 3.5, playhead at 3.5). Moving the
   selection end before the play position during playback (started at 2.0, at ~2.6 drag the end
   edge to 2.3) doesn't stop it: it plays to the file end. Loop on: playback started at 4.0
   ignores the selection; moving the end before the play position during a loop doesn't loop
   back. (synthetic events + dumps + record)
9. Rewind-and-play (Left Arrow and button): from a running playback, restarts at the selection
   start; with no selection, at the last clicked position; after opening a file, at 0. Play-again
   (Right Arrow and button): restarts at the last playback start. (synthetic keys, AX, record +
   dumps)
10. Mouse: during playback, a click stops it and puts the playhead and rewind point at the
    clicked time; a new selection drag stops it with the playhead at the selection start; Escape
    stops it with the playhead at the former selection start; an edge drag and a move during a
    looping playback don't stop it, and the loop uses the new bounds (rendered audio). (synthetic
    events + record + dumps)
11. Display: the playhead line in both panes at the playhead's position and a mark on the
    scrollbar track, both orientations. (screenshots + dump of the drawn positions)
12. Follow on, view 1.0–2.0 s, playing from 1.0: within 2 s of the playhead reaching the center
    the view is ≥ 4.9 s long and the playhead within 10% of the center; with follow off the view doesn't move; a manual scroll
    during playback turns follow off. (synthetic events + dumps)
13. Loop and follow flags remembered across a relaunch. Opening a file stops playback and
    resets the playhead to 0. (hooks + dumps)

Verification results (`python3 verify/verify_m4.py`, all criteria passed):

1. `verify_m3.py` (with `verify_m2.py`, `verify_m1.py`, `build.sh`, CMake): its toolbar check
   first failed because of the new Follow Playhead button; after allowing it, 54/54.
   `verify_m1.py` 28/28.
2. Transport buttons and the follow button found and enabled via Accessibility; after load
   playhead 0, loop and follow off.
3. I/O buffer 1440 frames at 48 kHz = 30.0 ms, 3 × the 100 Hz refresh period.
4. Rendered audio from 1.0 s sample-exact; playhead slope 0.996; lag = latency (30.6 ms) + less
   than one buffer; one playhead update per callback; Space stops and keeps the playhead.
5–7. File end, selection end (loop off) and loop: rendered audio sample-exact, rewinds as
   specified.
8. All five cases pass (stop + continue, start outside, moved selection, end dragged behind the
   playhead with loop off and on). The drag case needed the rule that the end is ignored while
   being dragged (see Playback in the spec).
9. Rewind-and-play and play-again, keys and buttons.
10–11. Both orientations: click / new selection / Escape stop playback as specified; edge drag and
   move during a loop keep playing with the new bounds (rendered audio); playhead line and
   scrollbar mark at the expected positions (screenshots `mouse_*_playhead.png`).
12. Follow off: view unchanged; on: 4.97 s view, playhead 8.8% from the center after 2 s
    (screenshot `c12_follow.png`); a manual scroll during playback turns it off.
13. Loop and follow remembered; opening a file stops playback, playhead 0.

Not checked automatically: how playback sounds on other output devices (Bluetooth latency) and
on displays with other refresh rates.

Review changes (after the first verification):

- Follow engages only when the playhead reaches the view center, and not at all while the
  expected end of the playback is in the view.
- After an automatic stop at the selection end the playhead stays there, so play-or-stop
  continues from the selection end; rewind-and-play goes back to the selection start.
- The last playback start is shown as a line (desaturated playhead red, under the playhead).
- New action set-last-playback-started (Down Arrow).
- The playhead (when stopped), the last start and the selection edges can be hovered and
  dragged; lines at the same position move together.
- Every direct change of the playhead by the user also sets the last playback start.
- Follow fix found while verifying: the view now moves along with the playhead (it used to stay
  about 0.5 s behind it, the 8.8% offset seen in criterion 12).

Additional acceptance criteria (`python3 verify/verify_m4_review.py`; mouse checks in both
orientations):

14. Follow on, view 1–6 s, playing from 1.0: while the playhead is before the center the view
    doesn't move; after it passed the center follow is engaged and the playhead is within 2% of
    the center. A playhead outside the view (view 5–6) engages it at once. (synthetic keys + dumps)
15. Follow on: no view movement and no engagement when the expected end is in the view —
    selection 2–3 in view 1.5–3.5 (loop off and loop on), file end in view 7–10 playing from 8.6.
    Looping with the end visible but the loop start not (view 2.4–3.4): follow engages. (dumps)
16. After the stop at the selection end (2–3): playhead 3.0; Space plays from 3.0 (rendered
    audio); Right Arrow plays from 3.0 again; Left Arrow from 2.0. (record + dumps)
17. The last-start line in both panes at its position and a mark on the scrollbar, the playhead
    line elsewhere. (dump of the drawn positions + screenshots)
18. Down Arrow during playback sets the last start to the playhead; Right Arrow then plays from
    there. (synthetic keys + dumps)
19. Dragging lines: stopped, hovering the playhead shows the resize cursor and dragging it moves
    the playhead, the last start and the rewind point (no selection made); the selection start
    with the playhead and last start on it drags all three; during playback the last start drags
    alone (playback goes on), and with the selection start on it both drag together. (synthetic
    events + dumps)
20. A click, a new selection and Escape put the last start at the new playhead. (synthetic events
    + dumps)

Review verification results:

- `verify_m4_review.py`: 23/23. Follow waits before the center and then keeps the playhead at
  the center (+0.0%); no engagement with the end in view; continue from the selection end
  (rendered audio from 3.0); Down Arrow set the last start to 2.109 during playback; all line
  drags in both orientations; last-start line and mark at the expected positions (screenshots
  `r_horizontal_laststart.png`, `r_vertical_laststart.png`).
- `verify_m4.py` with the updated criteria 6, 8 and 12: 27/28; criterion 12 now +0.0% from the
  center (was 8.8%). The failure was criterion 1: `verify_m3.py` criterion 5 started a navigator
  drag at 25% where Escape had left the (now draggable) playhead, so it moved the playhead
  instead of selecting. The test now moves the playhead away first; `verify_m3.py` then 54/54.

Not checked automatically: that the playhead can't be grabbed during playback (a moving line
can't be hit reliably with synthetic events; covered by the hover code path, which skips the
playhead while playing).

## 5. Time markers

- We need time markers in the navigation pane, for horizontal time in the top line of the pane, for
vertical top in the left column.
- The time markers consists if ticks and numbers (right of the ticks or below the ticks)
- The numbers should be in "min:sec.999" format
- If the user clicks or drags in the time markers area, it behaves differently: it does not change the
  selection, only the playhead or last-playback-started position.

Status: `done`

Review changes: the selection band is no longer painted over the strip; labels less dense (at
least 30 pt between labels instead of 8).

Acceptance criteria:

Test audio: the milestone 4 10 s noise WAV and the milestone 2 sine, plus a generated 12-minute
silent mono WAV for long-file labels. Mouse input uses the synthetic-event driver; checks run in
both orientations unless noted.

1. Builds; `verify_m1.py` … `verify_m4.py` and `verify_m4_review.py` still pass (scripts that
   depend on the navigator's waveform geometry may be adjusted to the strip). (CLI)
2. Layout: horizontal: the strip spans the navigator's top, about 18 pt tall, with the waveform
   below it and the scrollbar unchanged at the bottom; vertical: the strip is the navigator's left
   column, at least as wide as the widest label, with the waveform right of it. The main pane has
   no strip. No file loaded: no ticks. (dump of frames + screenshots)
3. Ticks, for the views 0–10 s (whole file), 1–2 s, 1–1.1 s (maximum zoom) and the whole 12-minute
   file, at two window sizes: major ticks at the multiples of the expected step (the smallest one
   in the list whose labels keep ≥ 30 pt apart (review change; was 8), computed from the dumped label frames), each tick
   within 0.5 pt of its time's position in the waveform's mapping; minor ticks evenly between, with
   the specified count; labels in the specified format (e.g. `0:05`, `0:01.5`, `0:01.05`, `10:00`);
   no label overlaps another or leaves the strip; no ticks outside 0 … duration. (dump +
   screenshots)
4. The ticks follow zoom, pan, window resize, divider drag, orientation switch and follow during
   playback (dump after each matches the visible range as in 3). (commands, synthetic events, dump)
5. Playhead and last-start lines are drawn through the strip; the selection band is not (review
   change; was drawn). (screenshot,
   pixel check at the line positions inside the strip)
6. Stopped, with a selection 2–3 s: a click in the strip at 5.0 puts the playhead, last start and
   clear point at 5.0; a drag 5.0 → 6.0 → 4.0 ends with them at 4.0 (playhead at ~6.0 in a dump
   mid-drag); the selection stays 2–3; playback doesn't start. Without a selection, Left Arrow
   then plays from the clicked point. A drag beyond the view end stops at the view end. (synthetic
   events + dumps)
7. Playing from 1.0: a press in the strip at 6.0 jumps the playback there: the rendered audio
   continues with the file's samples from 6.0 (record), playing stays on, last start 6.0,
   selection unchanged; moving the pointer to 7.0 before release changes nothing. With a
   selection 2–3 s and loop on, a press at 2.2 during playback from 5.0 then loops in 2–3
   (2.2 rather than 2.0: a press at 2.0 can land a pixel before the selection, which is outside it).
   (synthetic events + record + dumps)
8. Last-start line in the strip: hovering it shows the resize cursor; stopped (away from the
   playhead) and playing, dragging it moves only the last start, playback unaffected; a press on
   a selection edge's position in the strip acts as a plain strip press (moves the playhead), the
   selection is unchanged. (synthetic events + dumps)

Verification results after the review changes (`python3 verify/verify_m5.py`, run from
`prototype/`; screenshots in `verify/out/m5/`): 39/39 checks passed.

1. `verify_m4.py` (which runs `verify_m3.py` → m2, m1, `build.sh`, the CMake build) and
   `verify_m4_review.py` pass unchanged.
2. Horizontal: strip 18 pt at the navigator's top, waveform below, scrollbar at the bottom.
   Vertical: 53 pt left column. Not in the main pane; no ticks without a file.
3. Both orientations, 1000×700 and 700×450: whole file: 1 s step (`0:00`, `0:01` …, 5 minor
   parts; 2 s in the shorter vertical strip); 1–2 s: 0.1 s (0.2 s); 1–1.1 s: 0.01 s or 0.02 s;
   the 12-minute file: 1 min step up to `12:00`. Steps minimal, ticks within 0.5 pt, labels
   ≥ 30 pt apart and inside the strip.
4. Ticks match the view after zoom, pan, resize, divider drag, orientation switch and follow.
5. Pixels inside the strip: playhead red, last start desaturated red; inside the selection the
   strip stays untinted grey like outside it.
6. Click / drag (with a mid-drag dump) / drag past the view end, selection kept, no playback;
   ← afterwards plays from the clicked point.
7. A press at 6.0 during playback: the rendered audio continues sample-exactly from 6.0; dragging
   on changes nothing. Loop case loops in 2–3.
8. Last-start line: resize cursor; dragged alone stopped and during playback; presses at the
   selection edges in the strip move the playhead, the selection stays.

Not checked automatically: Option/middle-drag pan, scrolling and pinch inside the strip itself
(the same code as the navigator, which `verify_m3.py` covers).

## 6. Beat markers

- We need to introduce a new state, a list of beat markers. They contain:
  - their sample position
  - a "source" field: Placed | computed. Placed means it is placed by the user, won't be updated by the app. "Computed" means it was extrapolated by the app, from other, "placed" beats. All computed beats will be recalculated when the placed beats change (next milestone)
  - an optional "time_signature" field (4/4, 3/4, etc... ). Each beat either introduces a new time signature or inherits the previous.
  - a "first_beat" field: no | placed | computed. This field means the beat starts a new bar (it's downbeat). It can be set by the user (placed) or computed from the previous beats and time signature (next milestone)
- The presentation of the beats:
  - beats are displayed similarly to time. small ticks for beats which have "first_beat: no" and big ticks + number for the rest of the beats.
  - if the beat is a computed beat, instead of the small tick draw a dot
  - if the beat has "first_beat: computed" use a dotted line for the big tick
  - add a toggle to the the toolbar which toggles between displaying beats (default) or time only.
  - if there are no beats at all, the toggle is disabled and display time
- add a new indicator line in the time/beat marker area, a vertical line for horizontal time or horizontal line for vertical line. It should follow the mouse pointer's time coordinate.

Status: `done`

Acceptance criteria:

Test audio: the milestone 4 10 s noise WAV (44.1 kHz) with generated sidecar files. The main
test beat list: two pickup beats (placed, then computed), then bars of 4 beats at 120 BPM with a
mix of placed and computed beats and `firstBeat` placed / computed / no, and one time signature
change. Mouse input uses the synthetic-event driver; checks run in both orientations unless
noted.

1. Builds; `verify_m1.py` … `verify_m5.py` and `verify_m4_review.py` still pass (their files
   have no sidecar, so the strip shows time). (CLI)
2. Sidecar loading: a valid, unsorted file is loaded sorted, with every field as written; no
   sidecar → no beats; an empty array → no beats, no alert; each invalid case (not JSON, not an
   array, a missing field, an unknown `source` / `firstBeat` value, a malformed time signature,
   a negative sample, a sample ≥ the frame count, a duplicate sample) → an alert naming the
   sidecar file and the problem, the audio loaded, no beats; opening a second audio file
   replaces the beats. (CLI dump)
3. Beats mode, for the views 0–10 s, 2–4 s and 0–1 s at two window sizes: one mark per beat in
   the view, each within 0.5 pt of its time's position in the waveform's mapping; kinds as
   specified (big tick, dotted big tick for `firstBeat: computed`, small tick, dot); bar numbers
   1, 2, 3 … counting the downbeats, none on the pickup; no time ticks. (dump + screenshots)
4. Crowding: with a dense test list (240 BPM over the whole file) and the whole file in view:
   the bar number step k is the smallest power of two keeping ≥ 30 pt between labels (computed
   from the dumped label frames), the un-numbered downbeats are drawn as small marks, and small
   marks follow the 4 pt rule; zooming in brings back every bar number and all small marks.
   (dump)
5. Toggle: beats mode by default; the toolbar button and View → Show Beats (⌘B) both switch to
   time mode (the strip then has the milestone 5 time ticks) and back; the choice survives a
   relaunch; a file without beats disables the button and the menu item and shows time, and the
   next file with beats shows beats again. The vertical strip is at least as wide as the widest
   bar number and time label. (Accessibility + dump)
6. The marks follow zoom, pan, window resize, divider drag and orientation switch (dump after
   each matches the visible range as in 3). (commands, synthetic events, dump)
7. Pointer line: with the pointer over the navigator waveform at time t, and over the strip, the
   line is at t (within 0.5 pt) in both modes; over the main pane at time t, the line is at t
   (implementation finding: the panes share one visible range, so the "main-pane time outside
   the navigator's view" case can't occur); over the scrollbar or the transport pane, no line; with the pointer held
   still, a pan (scroll) moves the line to the pointer's new time. The line is visible in a
   screenshot (pixel check). (synthetic events + dump + screenshot)
8. A click and a drag in the strip in beats mode move the playhead as in milestone 5, the
   selection unchanged. (synthetic events + dump)

Verification results (`python3 verify/verify_m6.py`, run from `prototype/`; screenshots in
`verify/out/m6/`): 51/52 checks passed in the full run; the one failure was criterion 1, from two
timing flakes in the earlier scripts (`verify_m3` criterion 18, a vertical edge flip, and
`verify_m4` criterion 7, a loop recording cut to 0.33 s), both unrelated to the strip; a rerun of
`verify_m4.py` (with m3, m2, m1 and the builds) passed 28/28. With `SKIP_EARLIER=1`: 51/51.

1. `verify_m5.py` (with m1 … m4, m4_review) passes; `verify_m3.py`'s toolbar check now allows the
   Show Beats button.
2. The valid sidecar loads sorted with all fields; no sidecar / empty array: no beats, no alert;
   10 invalid cases (incl. "not an array of objects") each give an alert naming the file
   (“Could not read beats”), the audio loads without beats; opening another file replaces the
   beats.
3. Both orientations, 1000×700 and 700×450, views 0–10, 2–4, 0–1: marks within 0.5 pt, all four
   kinds, bars 1–5, no number on the pickup, no time ticks.
4. Dense list (12 min, 240 BPM), whole file → 0–150 → 0–60 → 0–10 s: horizontal k 64, 8, 4, 1 and
   small marks none, downbeats, all, all; vertical k 64, 16, 8, 1 and none, downbeats,
   downbeats, all; each k minimal.
5. Default beats; toolbar button and ⌘B toggle (menu checkmark follows); the choice survives a
   relaunch; without beats the button (AX) and the menu item are disabled, ⌘B does nothing, the
   stored choice is kept; vertical strip 53 pt in both modes.
6. Marks match the view after zoom, pan, resize, divider drag and orientation switch.
7. Pointer line at the pointer's time over the navigator, the strip and the main pane in both
   modes; none over the scrollbar or the transport pane; follows a pan under a still pointer;
   visible in screenshots.
8. Strip click and drag in beats mode move the playhead; the selection stays.

## 7. Computed beats and bars

- Introduce a new constant "beat_note". Later, we will expose it on the UI but now it's a constant but we already use it in calculations. The value is a rational number, the note duration to which BPM refers to. For now it's fixed to 1/4.
- Also, introduce 2 constants min_reasonable_bpm = 30 and max_reasonable_bpm = 240
- The the 'B' key is pressed, place a "placed" beat marker at the sample position where the mouse is hovering.  Don't add beat if there's another (placed) beat closer than 60/max_reasonable_bpm seconds.
- During playback 'B' works, too, but it's not the current mouse position but the playhead what counts.
- Shift+B also places a beat marker, with the first_bar field set to "placed".

Here's how we're handling computed beats and when first_bar == computed:

Whenever the user changes (creates, deletes, modifies) a "placed" beat,
- delete all computed beats
- clear all beat.bar == computed fields to "no"
- run this recomputation algorithm:

```
If there are less then 2 placed beats, done. Else do this:
current_bpm = none
loop, examine all adjacent (placed) beat pairs (b1, b2):
    if current_bpm is not none:
        insert as many computed beats between b1 and b2, distributed equally, which minimizes the
        difference between current_bpm and the resulting bpm between b1 and b2.
        The resulting bpm is `(N+1) * 60 / (time(b2) - time(b1))` where N is the number of computed beats inserted.
        Minimize abs(log(current_bpm / result_bpm))
        Then, set current_bpm = result_bpm
    else:
        result_bpm = bpm between b1 and b2 (`60 / (time(b2) - time(b1)`)
        if result_bpm >= min_reasonable_bpm:
            current_bpm = result_bpm

After the loop, if current_bpm is not none:
    continue inserting computed beats after the last beat until end of file, at current_bpm

current_time_signature = none
beat_in_bar = 1
loop, for all beats (computed and placed)
    if beat.time_signature is not none:
        current_time_signature = beat.time_signature
    if current_time_signature is none:
        continue
    if beat.bar == placed
        beat_in_bar = 1
    elif beat_in_bar == 1
        set beat.bar = computed
    # Advance beat_in_bar
    beat_in_bar = (beat_in_bar mod time_signature / beat_note) + 1
```

Interview additions: placed beats are autosaved to the sidecar file; a time signature dialog
when a new beat becomes the first one; beats per bar rounded up; dragging and deleting beat
marks in the strip (see the spec, "Placing and editing beats").

Status: `done`

Acceptance criteria:

Test audio: the milestone 4 10 s noise WAV, copied per test with its own sidecar file. Mouse and
key input use the synthetic-event driver; checks run in both orientations unless noted.

1. Builds; `verify_m1.py` … `verify_m6.py` and `verify_m4_review.py` still pass. (CLI)
2. Recomputation: for a set of placed-beat configurations (2 beats; 3+ beats with tempo changes
   needing N = 0, 1, 3 inserted beats; a first pair slower than 30 BPM; ties; time signatures
   4/4, 3/4, 6/8, 5/8, 7/8 and a change mid-file; placed downbeats resetting the bar), created by
   B / Shift+B, the dumped beat list equals a Python reference implementation of the spec's
   algorithm (samples exact). (CLI + dump)
3. B over the navigator, the strip and the main pane places a placed beat at the pointer's sample
   (within one point's worth of samples of the pointer line's time); Shift+B a placed downbeat;
   during playback B places at the playhead (within one display frame of the dumped playhead);
   refused with a beep and no change: within 0.25 s of a placed beat, the pointer over the
   scrollbar, no file. (synthetic events + dump)
4. Time signature dialog: shown for the first beat and for a beat placed before all others, not
   for later beats; numerator field digits only, prefilled 4; denominator popup 1 … 128 with 4
   selected; OK sets the signature (e.g. 3/4, 7/8), "Don't set" leaves none; during playback
   shown only after the stop. (Accessibility + dump + screenshot)
5. Strip editing (stopped, beats mode): hovering a beat mark shows the open hand; dragging a
   placed beat moves it, live recomputation in a mid-drag dump, stops 0.25 s before its
   neighbour; dragging a computed beat makes it placed, `firstBeat` unchanged; a click on a mark
   moves the playhead; Backspace over a placed beat deletes it, over a computed beat beeps and
   keeps it; deleting the signature's beat moves the signature to the next placed beat (and to
   the new first one when the first is deleted); during playback marks can't be grabbed or
   deleted. (synthetic events + dump)
6. Autosave: after each change the sidecar file equals the dumped beat list; reopening the file
   restores the beats; a sidecar in a read-only folder → "Could not save beats" alert, beats
   kept in memory. (CLI + dump)

Verification results (`python3 verify/verify_m7.py`, run from `prototype/`; screenshots in
`verify/out/m7/`): 31/31 checks passed in the full run.

1. `verify_m6.py` (with m1 … m5, m4_review) passes. `verify_m6.py` criterion 8 now presses the
   strip at 5.25 / 6.25 s, between beat marks: since this milestone a press on a mark grabs the
   beat (and its autosave rewrote the test's sidecar, which broke the later vertical checks).
2. Seven configurations equal the Python reference, sample-exact: 2 beats extrapolated; N = 0,
   0, 1, 3 inserted beats; a first pair slower than 30 BPM; 3/4 → 6/8 mid-file; 5/8 (3 per bar);
   7/8 (4 per bar) with a placed downbeat resetting the bar; no signature (no bars). Ties are not
   covered: an exact tie of two N values needs an irrational ratio of beat distances, which
   integer sample positions can't give.
3. Both orientations: B over the navigator and the strip, Shift+B over the main pane place at the
   pointer's sample; during playback B places at the playhead; refused with a beep within 0.25 s
   of a placed beat, over the scrollbar, and with no file.
4. Dialog for the first beat and for a beat before all others, not for a later beat; prefilled
   4 and 4 of 1 … 128; "1a2b" → "12"; OK sets 7/8 and 4/4; "Don't set" leaves none; during
   playback pending until the stop.
5. Both orientations: open hand on hover, closed hand while dragging, live recompute mid-drag,
   saved on release, stops at 1.75 before the 2.0 neighbour; a dragged computed beat becomes
   placed; a click seeks; Backspace deletes a placed beat, beeps on a computed one; signatures
   move to the next placed beat (4/4 to the new first, 3/4 from 4.0 to 6.0); during playback no
   hand, no drag, no delete.
6. The sidecar equals the dumped beats after each change; reopening restores them; a read-only
   folder gives "Could not save beats" and keeps the beats in memory.

## 8. Spectrogram

Let's introduce 2 view modes for the middle, analysis pane: waveform (the current) and spectrogram.
Make the 2 modes switchable by a drowpdown in the top-right corner of the pane.
When in spectrogram mode we need an additional slider: window length (10 ms - 500 ms, logarithmic)
The spectrogram is implemented by a simple STFT, the window centers placed at samples corresponding
to logical pixel coordinates. The window function is a gaussian (the default MATLAB gausswin) with
the nearest odd width that results in a standard deviation which is the half of the value set by
the window length slider. The FFT is fixed at 65536 points, we're displaying the logarithm of the
absolute value of the spectrogram. The FFT also needs to be resampled with a logarithmic frequency
axis. We need the frequencies from A0 to C9.

Interview additions: the Gaussian's standard deviation is half the slider value (window cut to
the FFT length if wider); a Retina toggle (per point or per physical pixel); a fixed frequency
scale of 14 points per semitone with Option/middle-drag panning across the time axis instead of a
frequency zoom; a 60 dB display range (−60 … 0 dB at amplitude zoom ×1); background computation
with a progress indicator and a column cache; pans by whole pixels (see the spec, "Spectrogram").

Status: `done`

Acceptance criteria:

Only the milestone 8 checks are run (`verify_m8.py`); earlier milestones are not re-verified.
Test audio (generated): 44.1 kHz WAV with separate tones, e.g. A2 (110 Hz) at −6 dBFS, A4
(440 Hz) at −20 dBFS, C8 (4186 Hz) at −40 dBFS and a chord, with silence between; a 96 kHz file
for the window cut. The Python reference is numpy, following the spec's formulas. Mouse input
uses the synthetic-event driver; checks run in both orientations unless noted.

1. Builds. (CLI)
2. Controls: the dropdown sits in the main pane's top-right corner; the progress indicator, the
   slider with its ms readout and the Retina toggle appear only in spectrogram mode; no controls
   with no file. The slider's ends give 10 and 500 ms and its middle about 70.7 ms (logarithmic).
   Mode, window length and Retina are restored after a relaunch; defaults are waveform, 50 ms,
   off. (screenshots; input driver + dump)
3. Levels: `specdump` matches the numpy reference within 0.01 dB wherever the reference is above
   −100 dB, for window lengths 10, 50 and 500 ms, Retina off and on. Each tone's peak row is the
   row of its note (±1 pixel) and reads its level within 0.5 dB. Columns are at the pixel-centre
   samples; nothing is drawn in the margins. (CLI)
4. Window: the dumped N equals the formula at 44.1 kHz (10, 50, 500 ms); the 96 kHz file at
   500 ms gives 65,535. (CLI)
5. Frequency axis: 14 points (28 pixels with Retina) per semitone; low notes at the bottom
   (horizontal) or left (vertical); the initial view centred on C4; Option-drag and middle-drag
   across the time axis pan it, stopping at A0 − ½ and C9 + ½ semitone; a pane larger than the
   range shows it centred; the view is kept across a mode switch and opening a file.
   (input driver + dump; screenshots of the test file)
6. Whole-pixel panning, both modes: after scrolls with fractional deltas, Option-drags (both
   axes), scrollbar drags and clicks, and follow during playback, every change of the view start
   is a whole number of pixels (relative error below 1e-6), except where it stops at a limit;
   small scrolls add up (two half-pixel scrolls move one pixel). (input driver + dump)
7. Cache: after a full computation, a pan by k pixels computes exactly k columns; a frequency pan
   and an amplitude zoom compute none; a window length change recomputes all visible columns.
   While busy (e.g. at 500 ms after a zoom), the busy flag is set and the progress indicator is
   visible, and the previous image is shown stretched; afterwards the image matches the
   reference (criterion 3). (input driver + dump; screenshot while busy)
8. Spectrogram mode keeps the main pane's behaviour: the selection band, playhead, last-start and
   pointer lines are drawn over the spectrogram; a drag selects, a click seeks, B places a beat;
   ⌘ + scroll across adds its dB to the image levels (the displayed range shifts accordingly).
   (The pointer line is the strip's: checked while the pointer is over the spectrogram.)
   (input driver + dump; screenshots)

Verification results (`python3 verify/verify_m8.py`, run from `prototype/`; screenshots in
`verify/out/m8/`): 107 of 108 checks passed in the full run plus the rerun of criteria 4 and 6
after two test fixes. The fixes were the tie rounding of N (the app takes 55,127 at 500 ms) and
fractional scrolls through the `scrollpan` hook (synthesized events carry whole points only).
The remaining check needs a Retina screen. The built-in display was not available, so the Retina
toggle could only be run at scale 1, and the physical-pixel pan and 28-rows-per-semitone checks
are not verified. Level match with the numpy reference: within 0.01 dB everywhere (measured
≤ 4·10⁻⁶ dB offline). Tone levels are compared only where the spectral peak is wider than a row
(for long windows the narrow peak falls between rows, which sit half a row off the note).

After review: the Retina toggle was removed (no visible difference); the spectrogram is computed
per point. The criteria above that mention Retina no longer apply. `verify_m8.py` without the
Retina checks: 109/110 in the full run (one follow check saw only 4 view moves in its 3 s
sampling window, none off the pixel grid); the rerun of criterion 6 passed 43/43.

## 9. Spectrum and piano keys

Developed interactively (experiments first, the specification written from the result): a small
spectrum pane showing the spectrogram's column at the playhead, with a piano-key outline on the
spectrogram's frequency axis; the analysis window drawn in the navigator; one zoom axis per
⌘-scroll gesture. Details: the spec, "Spectrum and piano keys".

Iterations: (1) the spectrum pane split off the main pane, the navigator inset to keep the time
axes aligned; (2) changed to an overlay on the spectrogram only, the navigator at full size;
(3) the key outlines clipped to the pane; (4) the ⌘-scroll axis lock and the analysis window in
the navigator.

Status: `done`

Acceptance criteria:

Only the milestone 9 checks are run (`verify_m9.py`); earlier milestones are not re-verified.
Test audio: the milestone 8 tones file (A2 −6 dBFS, A4 −20 dBFS, C8 −40 dBFS, a chord). Checks
run in both orientations unless noted. The dump additions are listed in the spec's
"Verification hooks".

1. Builds. (CLI)
2. Layout: the spectrum pane exists only in spectrogram mode with a file loaded. Horizontal: at
   the main pane's left edge, 120 points wide, the main pane's height; vertical: at its bottom
   edge, 120 points tall, the main pane's width. The navigator's and the main pane's frames are
   the same in both modes, so their time axes stay aligned. (dump; screenshots)
3. Spectrum levels: the dumped column matches the numpy reference (the milestone 8 formulas) at
   the playhead's sample within 0.01 dB wherever the reference is above −100 dB, for window
   lengths 10, 50 and 500 ms, with the playhead in each tone; its peak is in the tone's semitone
   row band. During playback the centre sample follows the playhead. (CLI: dump + numpy)
4. Frequency alignment: the spectrum's first row and row count equal the spectrogram's, also
   after a frequency pan (Option-drag on the spectrogram); in the screenshot the A4 tone's peak
   in the spectrum and its line in the spectrogram are at the same cross position (±1 point).
   (input driver + dump; screenshots)
5. Keys: the dumped outline lines follow the spec's geometry for the visible notes (black keys
   over their semitone, 63 % long from the back end; the white-key boundaries at E|F and B|C
   full length, the others at the black key's middle from its end to the front end; the back
   end at the left / top edge). No outline pixel is drawn outside the pane: in the screenshot the
   spectrogram next to the pane and the panes beyond its ends look the same as in waveform mode
   with the same view, apart from the spectrogram content. (dump; screenshots)
6. Input over the spectrum pane: a click and a drag there change neither the selection nor the
   playhead; the cursor is the arrow and there is no pointer line while the pointer is over it;
   a selection drag started on the spectrogram keeps working when the pointer moves over the
   pane. (input driver + dump)
7. Analysis window: in spectrogram mode the navigator's dumped polyline is centred at the
   playhead's axis position, spans N samples (from the window length) in the navigator's
   mapping, reaches both pane edges at its peak, and starts and ends on the zero line; it is
   absent in waveform mode and follows the window length slider and the playhead.
   (dump; screenshots at 50 and 500 ms)
8. ⌘-scroll zoom axis: a synthesized ⌘-scroll gesture (phases began / changed / ended) whose
   first event is mostly along the time axis zooms only time, even if later events are mostly
   across it; one starting across zooms only amplitude; wheel events without phases decide per
   event. (input driver with scroll-phase fields + dump; if macOS drops the synthesized phase
   fields, this check is done by the human on the trackpad)

Verification results (`python3 verify/verify_m9.py`, run from `prototype/`; screenshots in
`verify/out/m9/`): 96 of 98 checks passed in the full run; the two failures were a test bug (in
horizontal mode the "low end" / "high end" frequency drags went the other way; the geometry
matched there too). After the fix the rerun of criterion 5 passed 21/21, and criterion 2 was
rerun to see its output: 8/8. Spectrum levels match the numpy reference to 0.0000 dB at 10, 50
and 500 ms. Criterion 8 ran with synthesized scroll-phase events (the driver's new `scrollp`);
macOS delivered the phases, so no manual check was needed. One fix during verification: the
analysis window curve now has an even number of steps, so its peak is a sample and touches the
pane edges exactly.

## 10. Replace waveform display with min/max/rms

Replace the current simplistic waveform display method with the more common where for each pixel
column which corresponds to to a time point (horizontal time) or pixel row (vertical time) we
draw a line between the min and max samples in the neighborhood and also display a usually short line
from -rms to +rms. Where rms is the signal's RMS in the neighborhood of the time point.

Details: the spec, "Waveform display" (the neighbourhood is the column's time slice; the RMS
endpoints in a lighter accent tint over the accent-colored min/max bar).

Review changes (before verification): the RMS is drawn as its two endpoint marks instead of a
filled bar, and not at all at 1 ms per column or closer; ⌘ + vertical scroll in horizontal mode
zooms amplitude the other way (negative delta, two fingers up, zooms in) (criterion 7).

Status: `done`

Acceptance criteria:

Only the milestone 10 checks are run (`verify_m10.py`); earlier milestones are not re-verified.
Test audio (generated): the milestone 2 mono and stereo files (44.1 kHz), an 8 kHz mono file (so
that at maximum zoom a column holds less than one sample), a file with a silent stretch, and a
10-minute stereo file for timing. The reference is a numpy implementation of the spec's column
definition. Checks run in both orientations and in both waveform panes unless noted.

1. Builds. (CLI)
2. Column values: the dumped min, max and rms of every column match the reference within 1e-5,
   fully zoomed out (thousands of samples per column), at a middle zoom, and at maximum zoom on
   the 8 kHz file (under one sample per column); the column count is L (minus the columns in the
   margins); the columns at the file's ends use only the part inside the file. (dump + numpy)
3. Drawing: the dumped extents follow from the values: the min/max bar from max to min
   (positive up / right), at least 1 point thick (checked on the silent stretch); the RMS span
   symmetric around the zero line, absent at 1 ms per column or less and where rms is 0; with
   +20 dB amplitude zoom the values are multiplied by 10 and the extents clipped at the pane
   edges. (dump)
4. Continuity: neighbouring columns' value ranges overlap or touch (they share the edge value),
   at all three zoom levels. (dump)
5. Speed: on the 10-minute file, fully zoomed out, computing a pane's columns takes under 5 ms
   (the dumped time); a dump during playback with the view unchanged shows the cached columns
   reused. (dump)
6. Appearance: the accent-colored min/max bars with the lighter RMS endpoint marks over them,
   in both orientations, zoomed out and zoomed in (no marks at 1 ms per column or closer); in
   spectrogram mode the navigator still shows the analysis window over the waveform.
   (screenshots, checked by the human)
7. Amplitude zoom direction: in horizontal mode a ⌘ + scroll with a negative vertical delta
   raises the amplitude zoom and a positive one lowers it; in vertical mode a positive horizontal
   delta still raises it. (input driver + dump)

Verification results (`python3 verify/verify_m10.py`, run from `prototype/`; screenshots in
`verify/out/m10/`): 167 of 167 checks passed. Column values match the reference to within 1e-5
from 1.3 samples per column (8 kHz file at maximum zoom) up to 26,460 (10-minute file); the
margin and file-end columns are as specified. On the 10-minute file, fully zoomed out, a pane's
columns took 0.5–1.2 ms (debug build), and during playback they were reused, not recomputed.
The RMS marks are absent at 1 ms per column or less, and at +20 dB the bars are clipped. The
amplitude ⌘-scroll direction checks passed in both orientations. Screenshots for the human
check: `*_look_*.png` (zoomed out, a 2 s and a 0.5 s view of the noise burst, zoomed in, and
spectrogram mode).

## 11. Editor grid

In spectrogram mode, add the following control to the toolbar:

- A control named "Grid", a dropdown which opens a small dropdown panel with a list and a 3-choice radio button
   group: "straight", "triplet", "tuplet". Depending on the radio buttons, the list contains
   1/1, 1/2, ... 1/64 or 1/3, 1/6, 1/12, 1/24, 1/48 or if "tuplet" is active the list changes into
   a "1 / [   ]" control where "[   ]" is a textbox accepting any whole number 1..64.
- Add 3 types of lines to the spectrogram pane, oriented in the frequency direction, spanning the
  entire pane: bar, beat and grid lines. Bar should be the thickest, beat the middle and grid lines
  the thinnest.
- The bar and beat lines should be drawn where we have a beat+first_beat and beat markers. Grid lines
  should be drawn according to the current "Grid" selection. At every bar (first_beat) marker we
  start a grid division. Draw a line at every step as specified by the note duration given by the
  "grid" control, until we reach or surpass the next "first bar" beat marker. We don't need to
  draw grid lines where there's already a beat marker.
- I'm not sure about how the bar/beat/grid lines should be drawn. Of course we aim to maximum
  visibility no matter what the underlying spectrogram is. Maybe we should try 1-2-3 pixels thick
  50% opaque white lines with an additional 1 pixel 50% black lines as borders.
- The bar and beat lines should be drawn also in waveform mode, too.

Developed interactively (experiments first, the specification written from the result). Details:
the spec, "Editor grid". Iterations: (1) bar/beat/grid lines (3/2/1-point white cores with black
borders) and the Grid control; (2) a Grid lines checkbox, 1-point beat lines, dotted grid lines.
Decided on the way: the grid only between the first and the last downbeat (a default time
signature, so that there is always a first bar, comes in a later change); grid timing piecewise
through the beats; crowded lines thinned out; dark mode only (light-mode colors later).

Status: `done`

Acceptance criteria:

Only the milestone 11 checks are run (`verify_m11.py`); earlier milestones are not re-verified.
Test audio (generated) with beat sidecar files: 4/4 with a pickup beat and uneven beat spacing
(a placed beat off the computed tempo), 3/4, 6/8, 5/8, a time signature change within the file,
and a file with beats but no time signature. Checks run in both orientations unless noted. The
reference is a Python implementation of the spec's rules with exact fractions.

1. Builds. (CLI)
2. Line positions: the dumped `editorLines` of the main pane match the reference (kinds and
   times within 1 µs, axis positions within 0.01 point) for Straight 1/1, 1/4, 1/8, 1/16,
   Triplet 1/3, 1/12 and Tuplet 1/5, 1/7, in every test file; no grid line before the first or
   after the last downbeat, none on a beat; the file without time signature has only beat lines
   (no bars, no grid). (dump + Python reference)
3. Where lines appear: grid lines only in spectrogram mode with the checkbox on; bar and beat
   lines in both modes, also with Show Beats off; none in the navigator; none without beats.
   (commands + dump)
4. Crowding: zooming out step by step, the grid lines disappear exactly when two neighbouring
   lines would be closer than 6 points, then the beat lines, then the bar lines, as in the
   reference. (dump + reference)
5. Grid control: the checkbox and the Grid button are in the toolbar only in spectrogram mode;
   through Accessibility, opening the panel, choosing a kind and a value (and typing a tuplet
   value, including an invalid one, which is ignored) changes the grid as specified, each kind
   keeping its value; the settings survive a relaunch. (input driver / Accessibility + dump)
6. Appearance (dark mode): bar, beat and dotted grid lines distinguishable over the spectrogram
   and over the waveform, in both orientations; the open Grid panel. (screenshots, checked by the
   human)

Verification results (`python3 verify/verify_m11.py`, run from `prototype/`; screenshots in
`verify/out/m11/`): all checks passed, in three runs (the screen locked during the first full
run): criterion 5 15/15, criteria 3, 4 and 6 19/19, criterion 2 109/109 (each run including the
build). Line kinds, times and axis positions match the exact-fraction reference for all grid
values and test files, in both orientations; the crowding order and threshold match. Fixes
during verification: the tuplet field's accessibility name ("Tuplet value") clashed with the
Tuplet radio button; two test bugs (the field applies each keystroke, so typing "65" stops at
the valid 6; a 1/4 grid falls on the beats, so it rightly draws no grid lines). Screenshots
for the human check: `*_look_*.png` and the open panel, `panel_*.png`.

## 12. New bar/beat logic

Iterative; the requirements were worked out step by step (details: the spec, "Beat markers",
"Placing and editing beats", "Bars", "Editor grid").

1. No automatic beat computation: no interpolated or extrapolated beats, no `source` field;
   every beat is the user's (drag, delete and the minimum distance apply to all beats).
2. Selectable beats: plain click (only this beat), ⌘-click (toggle), ⇧-click (range from the
   anchor), Escape; selected beats drawn in the strip (3-point accent line, white borders).
   Cursor: resize arrows over a beat, an open hand anywhere in the strip with a selection;
   dragging moves all selected beats together without changing the beat order.
3. Context menu: one beat — "Beat within bar" (Auto (<n>) / Start bar (1st)), "Time
   signature…" (Continue / Change dialog), Delete; several beats — "Subdivide…", "Equalize beats
   within bars", Delete.
4. Bars: default 4/4, no time signature dialog when placing; `firstBeat` is `auto` / `start`; a
   time signature change starts a bar; bars count from the first forced bar start (bar 1),
   backwards before it (0, −1, …) in its signature; a bar ends early at the next forced bar start
   (effective time signature).

Status: `done`

Acceptance criteria:

Only the milestone 12 checks are run (`verify_m12.py`); earlier milestones are not re-verified
(their scripts write `source` / `placed` / `computed` sidecars and expect computed beats).
Test audio: a generated 20 s noise WAV (44.1 kHz) with generated sidecar files, mostly 38 evenly
spaced beats (0.5 s apart). The reference bar layout is a Python implementation of the spec's
"Bars" rules. Mouse input uses the synthetic-event driver; checks marked "both" run in both
orientations.

1. Builds. (CLI)
2. File format and bars: an old-format sidecar (`source`, `firstBeat` placed / computed / no)
   loads without an alert, `placed` → `start`, the rest → `auto`; after a change the saved file
   has no `source` and only `auto` / `start`. The dumped bar numbers, beats in bar and effective
   signatures match the reference for: no forced bar start (4/4 from the first beat); pickup
   beats before a start bar (bar 0, beats 3, 4); 7 beats before a 3/4 change (bars −2 partial,
   −1, 0); 4/4 with a start bar after 5 beats (4/4, 1/4, 4/4); 6/8 cut to 2 beats (4/8); 2/2 cut
   to 1 beat (1/4) then 3/4; 7/8 then 5/4. (dump + Python reference)
3. Mouse, both: the cursor is the resize arrow over a beat and the arrow elsewhere (no
   selection), an open hand anywhere in the strip with a selection; click selects only the beat;
   ⌘-click adds / removes; ⇧-click adds the range from the anchor (also after a ⌘-click); the
   selected beats are drawn. A drag from the empty strip moves exactly the selected beats by one
   amount (≈ the pointer's time change) and saves; a long drag in either direction stops at
   0.25 s from an unselected neighbour, the order unchanged, also with unselected beats between
   selected ones; a click on the empty strip clears the selection; without a selection a drag
   moves only the grabbed beat; Escape clears; Backspace deletes the selected beats.
   (synthetic events + dump)
4. Context menu, both: a right-click on an unselected beat selects it and opens the single-beat
   menu (section header, Auto (<n>) with the right ordinal, Start bar (1st), Time signature…,
   Delete; the current choice checked); choosing "Start bar (1st)" (keyboard) makes it a bar
   start, the earlier beats become pickup bars, and it is saved; with several beats selected a
   right-click on the empty strip opens the multi-beat menu (Subdivide…, Equalize beats within
   bars, Delete) and Delete removes them. (synthetic events + dump)
5. Time signature dialog: opens prefilled with the inherited 4/4 and "Continue"; editing the
   numerator or the denominator switches to "Change"; "Continue" resets to the inherited value;
   OK sets the signature (the beat starts a bar, the layout matches the reference, saved) and
   the menu then shows "Auto (1st)"; reopened it shows "Change" with the beat's own signature;
   "Continue" + OK removes it; Cancel changes nothing; a later beat inherits an earlier change.
   (hook commands through the dialog's code paths + dump)
6. Subdivide and Equalize: Subdivide's maximum n keeps 0.25 s (OK disabled above it); n = 2
   inserts one beat in the middle of each gap between neighbouring selected beats; Equalize
   evens out exactly the bars whose start and next start are both selected (bar starts and other
   bars unchanged); Subdivide is disabled without neighbouring selected beats, Equalize without
   a selected pair of bar starts. (hook commands + dump)
7. B / ⇧B place `auto` / `start` beats without any dialog. (synthetic events + dump)
8. Appearance (dark mode): the selected beats in the strip, both orientations; the single- and
   multi-beat menus; the time signature and subdivide dialogs. (screenshots, checked by the
   human)

Verification results (`python3 verify/verify_m12.py`, run from `prototype/`; screenshots in
`verify/out/m12/`): 74/74 checks passed in one full run (criteria 1–7; criterion 8 is the human
check). Bar layouts match the reference in all seven cases; mouse selection, moving and its
limits, Escape and Backspace pass in both orientations; the context menus open on real
right-clicks and their items work (chosen with the keyboard). Fixes during the experiments'
testing: "Continue" in the time signature dialog switched itself back to "Change" (resetting the
numerator first gave 4/8 ≠ 4/4 for a moment); test-side: menu actions arrive after the menu's
fade-out, Accessibility presses don't run context menu items, two wrong expectations (beat 6's
Auto ordinal; a 6/8 on the first forced bar start also counts the pickup in 6/8). Screenshots for
the human check: `*_mouse_selected.png`, `*_menu_menu_single.png`, `*_menu_menu_multi.png`,
`tsdialog_ts_continue.png`, `tsdialog_ts_change.png`, `subdivide_subdivide.png`.

## 13. Note drawing

Iterative; the requirements were worked out step by step (details: the spec, "Spectrogram",
"Editor grid", "Notes", "Session file", "Placing and editing beats").

1. Grid lines in a new style: 1 point, alternating 4-point dashes of 50 % black and white that
   move along the line; shown only while the Grid panel is open (the checkbox is gone); also in
   the partial first bar.
2. Mouse over the spectrogram: never changes the playhead, the last start or the selection; only
   pan and zoom (and placing notes).
3. Hover cell: the grid cell under the pointer (one grid step from the bar start, cut at the bar
   line; one semitone high) in the moving dashes style; copies at the harmonics 2 … h (Harmonics
   dropdown, 1 … 5), 12 · log2(i) semitones higher.
4. Spectrogram controls: [Harmonics] [Grid] [View] in one row, the window length slider below.
5. Notes: a click places a single-segment note in the hover cell, drawn as a capsule (an ellipse
   when short) with a black and a white outline offset by a point. Notes are note trajectories on
   the beat grid (grid locations: beat + exact τ; points with pre/post pitch; an end).
6. Session file `<audio>.session.json` with the beats and the notes (replaces `.beats.json`, no
   backward compatibility). Beats a note uses can't be deleted, and no beat can be inserted
   between them.

Status: `done`

Acceptance criteria:

Only the milestone 13 checks are run (`verify_m13.py`, run from `prototype/`); earlier milestones
are not re-verified (their scripts write `.beats.json` sidecars). Test audio: a generated 20 s
WAV (44.1 kHz; a 440 Hz sine with a little noise) with generated session files, mostly 38 evenly
spaced beats (0.5 s apart, 4/4 from the first beat). Mouse input uses the synthetic-event driver;
checks marked "both" run in both orientations. Hover-cell times are compared with a Python
implementation of the spec's cell rule.

1. Builds. (CLI)
2. Grid lines, both: with the Grid panel closed the main pane has bar and beat lines and no grid
   lines; opened (1/16), grid lines at every 1/16 step; closed again, none; no "Grid lines"
   checkbox and no Grid control in the toolbar. (hook commands + dump)
3. Spectrogram mouse, both: a click, a drag, a ⇧-click, a drag on a selection edge and a drag on
   the playhead change neither the playhead, the last start nor the selection; the cursor over a
   selection edge is the arrow; an Option-drag pans time and frequency; in waveform mode a click
   still moves the playhead. (synthetic events + dump)
4. Hover cell, both: the cell matches the reference for 1/16, 1/2 (two beats), 1/1 (the bar) and
   triplet 1/6 in 4/4; for 1/2 in a 3/4 bar (two beats, then one cut at the bar line); for a
   triplet 1/3 in a two-beat pickup (counted back from bar 1, the first cell cut at the first
   beat); for 1/2 in the last bar (cut at the last beat); its note is the one under the pointer
   and its rectangle contains the pointer, one semitone (14 points) high. No cell before the
   first or after the last beat, off the spectrogram, or in waveform mode. The 1/8 grid lines
   also fill the pickup. The dashes move while a cell is shown and the timer stops without one.
   (synthetic events + dump + Python reference)
5. Placing notes, both: clicks store notes at exactly the hover cell's note, start and end
   (samples); a second click on the same note, a drag and an Option-click add none; neighbours
   in time and in pitch touch without overlapping; a 1/32 note shorter than its height (drawn as
   an ellipse). (synthetic events + dump)
6. Controls and harmonics, both: [Harmonics] [Grid] [View] in one row in that order, the window
   slider row below, right-aligned; in waveform mode only the View dropdown; harmonics 1, 3, 5
   give 0, 2, 4 copies of the hover cell, each 12 · log2(i) semitones higher (± 1 point) and the
   same size; a click with harmonics 5 places one note at the fundamental.
   (hook commands + synthetic events + dump)
7. Storage and beat protection: two placed notes give exactly the expected session file
   (`{beats, notes}`; a 1/2 note = beat 8 → beat 10, a 1/8 note = beat 13 + 1/2 → beat 14);
   their used beats are 8 … 10 and 13 … 14; reopened, the notes come back at the same place;
   deleting a beat inside a note, or a selection with a note's end beat in it, beeps and deletes
   nothing; deleting a free beat works and the notes keep their times; B inside a note beeps, B
   elsewhere adds a beat; Subdivide with a gap inside a note beeps without a dialog; moving a
   note's start beat moves the note's start; a hand-written three-point trajectory (fractional
   pitches, τ 1/3) loads and is written back unchanged after another change. Invalid files are
   rejected with the alert and no beats: an old beats-only array, a legacy `firstBeat` value,
   τ = 1, an end before the start (`ONLY=7b`, without input events). (synthetic events + hook
   commands + dump + the session file)
8. Appearance (dark mode): the grid lines in the new style with the panel open; the hover cell
   (1/16 and 1/2); the harmonic copies; placed notes (capsules, the ellipse, a close-up); the
   spectrogram controls; both orientations. (screenshots, checked by the human)

Verification results (`python3 verify/verify_m13.py`, run from `prototype/`; screenshots in
`verify/out/m13/`): one full run, 104/105 checks passed (criteria 1–7; criterion 8 is the human
check). The failure was test-side: "the dashes move" read the dash phase before a screenshot and
again after 0.4 s; the phase wraps every 8 points (1 s), and with the screenshot's time the two
readings landed one full cycle apart. Fixed by reading it right before a 0.2 s wait; criterion 4
was rerun (`ONLY=4`): 34/34 passed. Fixes during the experiments' testing: harmonic copies above
the pane were drawn over the scrollbar (the main pane now clips to its bounds); test-side: probe
points under the spectrum pane, a pitch neighbour offset from a wrong pane size, a pickup layout
with a full pickup bar, invalid session files checked without input events (the error alert
keeps the window from becoming key; `ONLY=7b`), exact beat times with the `beatat` hook.
Screenshots for the human check: `*_grid_open.png`, `*_hover_cell16.png`, `*_hover_cell2.png`,
`*_harmonics_harmonics5.png`, `*_hover34_pickup_lines.png`, `*_notes_placed.png`,
`*_notes_closeup.png`, `*_harmonics_controls.png`.

## 14. Note selection and deletion

Iterative; started as "advanced note editing" (selection and deletion, entering multi-segment
notes), narrowed to selection and deletion; entering multi-segment notes and editing with the
handles come later. Details: the spec, "Notes".

1. Note rendering per segment: sloped capsules between the post- and the next pre-pitch;
   pre → post capsules at points whose pitches differ (across the first point); ellipses for
   short segments (no pre → post capsules next to them); one merged black/white outline.
2. Hovering a note: handles on the hovered segment (moving dashes circles at full opacity with a
   black/white cross; three, one or none by length); the open hand over a handle; the note's
   harmonic copies instead of the hover cell.
3. Selection by segment: click (one segment), double-click (the whole note), ⌘-click (toggle),
   a click elsewhere clears (and places a note), ⇧-drag rectangle (live, from the selection at
   the press; no hover feedback meanwhile); accent fill and outline.
4. Backspace deletes the selected segments (splitting or trimming notes); Escape clears the note
   selection.

Status: `done`

Acceptance criteria:

Only the milestone 14 checks are run (`verify_m14.py`, run from `prototype/`). Test audio: the
milestone 13 WAV (20 s, 440 Hz sine and a little noise) with 38 beats 0.5 s apart and four
hand-written notes in the session file: A flat (beats 6 → 8, MIDI 57); B a three-segment glide
(beats 9 → 11 → 13 → 15, pre ≠ post at every point, the first segment sloping 62 → 64); C two
1/8-beat segments (ellipses, pre ≠ post between them); D half a beat (between 1 and 3 widths
long). Mouse input uses the synthetic-event driver; everything runs in both orientations.

1. Builds. (CLI)
2. Shapes: every segment's end circles are at its start and end locations (inset by the radius,
   ± 1 point) and at the start's post- and the next pre-pitch (14 points per semitone, ± 1); A is
   one flat capsule with no pre → post capsule; B has pre → post capsules across its first point
   (from the pre-pitch before it) and between the segments at both inner points; C's segments are
   ellipses without pre → post capsules. (dump)
3. Hover: on A's middle and end handles the cursor is the open hand and A's segment is hovered
   with 3 handles; between handles hovered with the arrow; on B's middle segment only that
   segment is hovered; D shows only the middle handle; C (an ellipse) is hovered without
   handles; away from the notes nothing is hovered. (synthetic events + dump)
4. Over a note with harmonics 3: no hover cell, two copies of the note 12 and 19.02 semitones
   higher; a click on the note places nothing; away from the notes the hover cell and its copies
   are back. (hook commands + synthetic events + dump)
5. Selection: a click selects one segment (A; B's middle one only); a double-click selects all of
   B; ⌘-click removes and adds single segments (also an ellipse); ⌘-click on empty spectrogram
   changes nothing; a plain click there clears the selection and places a note. ⇧-drag from a
   selection of C's first segment: over A and D both get selected live, shrunk to A D is
   unselected, shrunk to nothing only C's segment remains, grown again both return, the
   rectangle shown and no hover feedback at every step; on release the selection stays and the
   rectangle is gone. A rectangle around B's last segment selects only that segment. Escape
   clears the selection. (synthetic events + dump)
6. Deleting: Backspace with B's middle segment selected splits B into its first segment (ending
   at the middle point with its pre-pitch) and its last (starting with pre = post), saved;
   deleting all of A removes it and its beat 7 can then be deleted; deleting C's second segment
   trims C to its first. (hook commands + key events + dump + the session file)
7. Appearance (dark mode): the glide and the ellipses, handles with crosses, the note's harmonic
   copies, a selected segment and a selected whole note, the selection rectangle mid-drag, the
   notes after deleting; both orientations. (screenshots, checked by the human)

Verification results (`python3 verify/verify_m14.py`; screenshots in `verify/out/m14/`): one full
run of the current code, 69/69 checks passed (criteria 1–6; criterion 7 is the human check).
Test-side fixes during the experiments: probes at an ellipse's end circle instead of its centre,
and under the spectrum pane in vertical mode (the vertical view now ends at 12 s). Screenshots:
`*_render_notes.png`, `*_render_hover_a.png`, `*_render_hover_b.png`, `*_render_closeup_b.png`,
`*_render_note_harmonics.png`, `*_render_segment.png`, `*_render_whole.png`,
`*_render_band.png`, `*_delete_after_delete.png`.

## 15. Single-segment notes: creating by dragging, editing pitches

Started as "creating and editing multi-segment notes" (press-drag with a 1-second hold timer on
the handles to add segments; implemented, tried, then dropped): note trajectories don't work in
practice. Notes become single segments, the only building block: a start and an end, each a grid
location and a pitch. Details: the spec, "Notes" and "Session file".

1. Remove note trajectories (points with pre- and post-pitches, pre → post transitions, the
   multi-segment model, rendering, selection by segment, splitting on delete, the hold timer and
   its pie) from the code, the session file and the UI.
2. Session file notes: `{"start": {beat, tau, pitch}, "end": {beat, tau, pitch}}` (no backward
   compatibility).
3. Drawing: one capsule from the start pitch to the end pitch (an ellipse when short).
4. Selection and deletion by note (click, ⌘-click, ⇧-drag rectangle; a double-click is a click).
5. Creating by dragging: a press in the hover cell starts a note; dragging over later cells
   extends it to the pointer cell's end, with the end pitch at the pointer's note (a glide);
   invalid places (before the start, no cell, under the spectrum pane) keep the last note and a
   release there adds nothing; Escape cancels; a click places the one-cell note.
6. Editing pitches with the handles: start handle the start pitch, end handle the end pitch,
   middle handle both; whole semitones; selects that note; Escape restores; no time movement.

Status: `done`

Acceptance criteria:

Only the milestone 15 checks are run (`verify_m15.py`, run from `prototype/`). Test audio: the
milestone 13 WAV with its 38 beats 0.5 s apart (the last at 19 s); Grid 1/8 (two cells per beat).
Mouse input uses the synthetic-event driver; the dump has the notes (start, end, shape, hovered,
selected), the creation state and the handle-drag state. Everything runs in both orientations.

1. Builds; no note-trajectory types or code are left (no points, pre/post pitches, transitions,
   segment references, hold timer). (CLI: build + source search)
2. Session file: a file with notes in the new format loads (start and end locations and
   pitches as written); a change writes them back in the same format; a file in the old
   `points` format is rejected with the "Could not read the session" alert. (session files +
   dump, without input events)
3. Drawing and hover: a flat note, a glide (its end circle the pitch difference × 14 points
   higher, ± 1) and a short note (an ellipse) as written; hovering shows the handles (three,
   one or none by length) with the open hand over them, and the note's harmonic copies.
   (synthetic events + dump)
4. Selection and deletion: a click selects one note (a double-click too); ⌘-click adds and
   removes; a ⇧-drag rectangle selects the notes fully inside it, live; Escape clears; Backspace
   deletes the selected notes, saved, and their beats can be deleted then. (synthetic events +
   key events + dump + the session file)
5. Creating by dragging: a press in an empty cell, then three cells later and two semitones up:
   the note being created runs from the press cell's start to the pointer cell's end, ending two
   semitones higher, its end handle drawn, no hover cell; on release it is added (start pitch =
   the press note, end pitch +2), saved, nothing selected. A click without moving places the
   one-cell note. (synthetic events + dump + the session file)
6. Invalid places and Escape: the pointer before the start cell, under the spectrum pane and
   after the last beat leave the note as it was, marked invalid; back over a valid cell it
   follows again; a release while invalid adds nothing; Escape mid-drag adds nothing; a drag may
   end overlapping an existing note. (synthetic events + key events + dump)
7. Editing: dragging a glide's start handle 2 semitones up changes only its start pitch, the end
   handle only the end pitch, the middle handle both; a short note's only handle moves both;
   each drag selects only that note, shows the closed hand while dragging and saves on release;
   Escape mid-drag restores; locations never change. (synthetic events + key events + dump + the
   session file)
8. Appearance (dark mode): flat, gliding and short notes, a hovered note with handles, a glide
   being dragged out, a handle drag in progress, selected notes; both orientations.
   (screenshots, checked by the human)

Verification results (`python3 verify/verify_m15.py`; screenshots in `verify/out/m15/`): full run
67/74; the 7 failures were all in criterion 6 and test-side (the driver's drags pass
intermediate points over valid cells, which the note rightly followed, before reaching the
invalid place; the checks now compare within the invalid area). Rerun of criterion 6 (`ONLY=6`):
20/20. So all 74 checks pass (criteria 1–7; criterion 8 is the human check). Screenshots:
`*_notes_notes.png`, `*_notes_hover_glide.png`, `*_notes_selected.png`, `*_notes_band.png`,
`*_drag_glide_drag.png`, `*_edit_handle_drag.png`. The milestone 13 and 14 scripts use the old
session format and no longer run (earlier milestones are not re-verified).

## 16. Extend note editing

Note editing is restricted, no movement along time is possible. Now we allow it:

- time movement of note start and end is allowed. It snaps to grid points and their current location (which might not be on grid). The start and end points can be moved after the end or before the start, which reverses their roles. They can't be on the same location, though
- grabbing the middle handle moves the entire note. It snaps to all locations where either the start or end points are on grid location, or their current location.
- the existing pitch direction movement still should work

Clarified: one drag changes time and pitch at once; an ellipse gets a middle handle (at its
centre) and moves like a short note (lengths of short notes are edited zoomed in); a moved note
keeps its length in beat positions. Details: the spec, "Editing notes with the handles".

Status: `done`

Acceptance criteria:

Only the milestone 16 checks are run (`verify_m16.py`, run from `prototype/`). Test audio: the
milestone 13 WAV; the session file's beats are 0.5 s apart, except a stretch 0.25 s apart (a
tempo change) for criterion 4; Grid 1/8 (grid points at the beats and halfway between them).
Mouse input uses the synthetic-event driver; the dump has the notes (start, end, shape, handles)
and the handle-drag state. Everything runs in both orientations.

1. Builds. (CLI: build)
2. Start and end handles along time: on a note whose start is off the grid (τ 1/3), dragging the
   start handle along time puts the start only on grid points (pointer between two: the nearer
   one) or, back near the press, on its own τ 1/3; the end, the pitches and the other notes stay.
   A drag along time and 2 semitones up changes the location and the start pitch in one drag.
   The same for the end handle. Release saves the new note. (synthetic events + dump + the
   session file)
3. Swapping and coinciding: dragging the start handle past the end makes the dragged point the
   end (keeping its pitch) and the old end the start (keeping its pitch), and back again; with the
   pointer exactly at the other point's location, the dragged point is on a neighbouring grid
   point, never on that location. (synthetic events + dump)
4. Moving the whole note with the middle handle: the note moves only by offsets that put its
   start or its end on a grid point (for the τ 1/3 note: also positions where only its end is on
   the grid), or back to where it was; its length in beat positions and its pitches stay (2
   semitones up moves both); moved into the 0.25 s stretch, its length in seconds halves and in
   beat positions stays; it stays between the first and the last beat with the pointer beyond
   them. Release saves. (synthetic events + dump + the session file)
5. Short notes and ellipses: a short note shows only the middle handle and an ellipse shows it at
   its centre, with the open hand over it; dragging either moves the whole note (time and pitch).
   (synthetic events + dump)
6. Escape and beats: Escape mid-drag (end handle, middle handle) restores the locations and
   pitches; after a note is moved off some beats, those can be deleted, the beats it now uses
   can't. (synthetic events + key events + dump + the session file)
7. Appearance (dark mode): an ellipse with its handle, an end handle being dragged along time,
   a swapped note mid-drag, a whole note being moved; both orientations. (screenshots, checked by
   the human)

Verification results (`python3 verify/verify_m16.py`; screenshots in `verify/out/m16/`): 35/35
checks pass on the first run (criteria 1–6, both orientations; criterion 7 is the human check).
Screenshots: `*_edit_start_handle_drag.png`, `*_edit_end_handle_drag.png`, `*_edit_swapped.png`,
`*_edit_ellipse_handle.png`, `*_edit_short_move.png`, `*_move_whole_move.png`.

## 17. Simple MusicXML export

Please add a MusicXML export feature.

- Display a dialog box asking for
  - clef, choices: "treble", "treble 8va bassa", "bass", "bass 8va bassa"
  - key signature: all possible major and minor keys, major and minor combined, like "C/Am"
- When the user clicks on the OK button, open a file save dialog and save the notes

Clarified: rhythms exact (any tuplet); glides as the start pitch with a glissando to a grace
note at the end pitch; identical spans form chords, other overlaps go into more voices; all
notes, from the first to the last bar with notes, empty bars as rests. Details: the spec,
"MusicXML export".

Status: `verified`

Acceptance criteria:

Only the milestone 17 checks are run (`verify_m17.py`, run from `prototype/`). Test audio: the
milestone 13 WAV. The exported files are parsed in Python (checking the MusicXML structure,
durations summed per bar and voice, pitches, tuplets, ties, voices, glissandi) and opened with
MuseScore 4's command line (`mscore -o file.pdf / .png`), which must convert them without error.

1. Builds. (CLI: build)
2. Menu and dialog: File → Export MusicXML… (⌘E) is disabled without notes; with notes it shows
   the dialog with the two popups and their 4 and 15 choices, defaults Treble and C/Am; OK opens
   the save panel with `<name>.musicxml` in the audio file's folder; saving writes the file
   with the chosen clef and key; Cancel exports nothing; the choices are remembered after a
   relaunch. (synthetic events + dump + the written file)
3. Bars and simple rhythm: 4/4 bars with quarter, half, dotted, eighth notes and rests: each bar
   (and each voice in it) sums to its time signature; notes across a bar line are tied; empty
   bars between notes are whole rests; a pickup with a note is an implicit measure; a 3/4 and a
   5/8 bar get their `<time>`; a note in a 5/8 bar's short last beat has its τ of an eighth.
   (`exportxml` + parsing)
4. Tuplets, exact: beats with notes on τ 1/3, 1/5, 1/6 and 1/7 get 3:2, 5:4, 3:2 and 7:4
   tuplets with the right note types and bracket starts and stops; a note from τ 1/3 of one beat
   to τ 1/3 of the next is split at the beat with a tie; summed durations equal the exact note
   lengths (as fractions). (`exportxml` + parsing)
5. Pitches, clefs, keys: MIDI 60, 61, 70, 59 spelled C4, C♯4, A♯4, B3 in G major and C4, D♭4,
   B♭4, B3 in F major; a fractional pitch rounded; the four clefs as specified (sign, line,
   octave change), pitches unchanged by the clef; `<fifths>` for C♭/A♭m … C♯/A♯m is −7 … 7.
   (`exportxml` + parsing)
6. Chords, voices, glides: two notes with the same span form a chord; a note overlapping
   another (different span) goes to voice 2, each voice summing to the bar; a glide is its start
   pitch with a glissando (`<slide>`) start, followed by a grace note at its end pitch with the
   glissando stop. (`exportxml` + parsing)
7. MuseScore: every file from criteria 2–6 converts with `mscore` without error; the PNGs of
   the criteria 3, 4 and 6 files show the notation as described. (CLI + images, checked by the
   human)
8. Appearance: the export dialog (dark mode). (screenshot, checked by the human)

Verification (2026-11-28): `verify_m17.py`: 29/30 on the first run. The failing check read the
sheet from the first visible window, which wasn't the main window here, though the sheet was
showing (the screenshot). The dump now has `exportDialog.sheet` (any window with a visible
sheet), and the check waits for it. The screenshot also showed the Key popup not aligned with
the Clef popup, so both are now left-aligned in their column. Rerun of criterion 2 (`ONLY=2`):
8/8. So all 30 checks pass (criteria 1–7). Human checks: MuseScore renders
`verify/out/m17/mscore_simple-1.png`, `mscore_tuplets-1.png`, `mscore_voices-1.png`
(criterion 7); `verify/out/m17/menu_dialog.png` and `menu_save_panel.png` (criterion 8).

## Fine-tuning (to do later)

- Don't drag playhead/last-playback-start when dragging selection edge
- Revise follow-logic
- Better last-playback-start marker color
- Don't draw the playhead and last-playback-started markers on the scrollbar if they are in the view range. Draw only those which is off screen.
- Start saving session file to /tmp, on close/exit ask for keep/delete session next to original file.
- drag-beat should be a different mouse icon like <||> or something
- right-click on beat brings up beat menu with settings/delete
- Change max zoom to 500 ms
- Compute beats until the first beat after the end of file (including that)
- Compute beats backwards before the first beat
- If there are no placed first beats, make the first in-file beat the first computed first beat.
- If there are placed first beats and it has a time signature, compute backwards from that
- without time signature, use 4/4, draw at bar 1.
