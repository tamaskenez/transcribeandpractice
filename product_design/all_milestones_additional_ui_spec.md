# UI decisions

This document should all the additional UI decisions that has been left out from the milestone-XX.md
document and had to be made during the implementation of the SwiftUI backend or had to be figured
out during the implementation of other backends (JUCE, etc...).

It serves as additional specification to keep the different backends as close as possible.

Texts and sizes (in points, without title bar and menu bar) are in `src/app_constants.json`.

## Welcome window

- Title: the app name. Fixed size, can be minimized, centered on the screen.
- Content, from top to bottom: the app name in large title font, the Open… button, and the drop hint, dimmed, centered
  in a dashed rounded rectangle which fills the rest of the window. Margin 24, spacing 20.
- Open… is the default button (Return presses it).
- Closing it needs no decision from the App: the UI closes it and sends only `WindowClosed`, no `CloseCommand`.

## Session window

- Title: the filename, without the path.
- Resizable, the minimum size is `main_window_min_*`.
- The first one is centered on the screen. Further ones are placed 24 points right and down from the most recently
  opened session window that is still open.
- Content, centered: the filename in title font (selectable text), below it a two-column grid, left-aligned, with dimmed
  labels:
  - Sample rate: integer, "Hz"
  - Length: 3 decimals, "s"
- The numbers are formatted according to the user's locale.

## Menus

- Shortcuts: Open… Cmd+O, Close Cmd+W, Quit Cmd+Q (Ctrl instead of Cmd on Windows and Linux).
- Open… applies to the active window. If none of the app's windows is active, it applies to the welcome window if that's
  open, otherwise it does nothing.
- Close is also available for the welcome window.
- Quit exits right away, without closing the sessions one by one (no `CloseCommand` or `WindowClosed`).

## Open dialog

- Shown attached to the window it was invoked from (macOS: sheet).
- A single file can be chosen, only audio files are offered.
- Open… is ignored while the window already has an open dialog or an alert.

## Drag and drop

- Files can be dropped anywhere in the window, in the welcome window too, not only in the dashed rectangle.
- Any file is accepted, regardless of type. The App reports the ones it can't open.
- Multiple files can be dropped, each opens in its own session window (one `UserPickedFileToOpen` per file).
- Highlight while dragging over the window: the dashed rectangle in accent color (welcome window), a 3-point
  accent-colored rounded border, inset by 4 points, along the window's edge (session window).

## Error alerts

- Warning style, attached to the window the file was opened from (macOS: sheet).
- If the welcome window has closed in the meantime (several files were dropped on it, one has opened, a later one
  failed), the alert is free-standing.
