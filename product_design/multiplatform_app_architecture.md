# Architecture

This is the architecture of music transcription & practice desktop app, intended for Win/Mac/Linux.

A C++ core application driving native UI layers as backends. This is not a typo, the UI is backend,
not frontend.

The application state is stored in a centralized, reactive structure, which means a network of
primary and computed variables, which are updated on demand, with built-in undo/redo and snapshot
support.

Downstream events are mostly synchronous function calls (app -> UI).
Upstream events (UI->app) are asynchronous messages.

The UI has direct, read-only view on application state.
