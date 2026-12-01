# Transcribe & Practice application

We're creating a music transcription and practice application.
It's a multiplatform desktop application. See `./product_design`.

## Work completed

We have created a prototype app (`./prototype`, SwiftUI) to explore UI design questions. The
prototype will be used as the base of the UI of the final app.

The architecture was validated by a proof of concept, a toy app implemented with both frontends.
It's the reference implementation for the actual app:

- `src/01_archpoc`: the C++ core (AppState, App) and its tests
- `src/02_archpoc_swiftui`: the SwiftUI frontend
- `src/03_archpoc_juce`: the JUCE frontend

## Current work

We're starting the actual app on the multiplatform, reactive architecture described in
`product_design/multiplatform_app_architecture.md`. The SwiftUI frontend (macOS) is developed first,
a JUCE frontend (Windows, Linux) follows after major milestones.

Implementation in

- src/04_the_app
- src/05_the_app_swiftui
- src/06_the_app_juce
