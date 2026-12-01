# Application specification

This document describes the final state of the application. During the milestones we're aiming for
less but eventually we need to get here.

# High-level UI flow

## Document, session

The "document" of the app the entire "session" which is:

- an audio file (mandatory, there's no "empty sessions")
- associated data (musical notes entered by the user)
- user settings which belong to sessions (pane positions, spectrogram window function, grid subdivision,...)
- window size, position

## Application windows, opening, closing

The app can have multiple windows, each one session. The app tracks its open windows/sessions all the
time (like Google Chrome). User can close one window or the entire app. Closing the one window
close just the session. Closing the last window exits the application. Launching the application,
if it's not open, either opens a standalone, smaller open-or-drag window (if there were no previous
sessions) or all the previous sessions (the last window that was closed or all all windows if the
application was closed with the ApplicationName|Quit menu.

The sessions run in the same process.

## Welcome window

The window's content:

- Open.. button
- Open Recent dropdown
- A surface that says "Drag audio file here"
- TBD: buttons help/support/buy (see the Capo application)
- ApplicationName menu with About and Quit
- File menu with Open..., Open Recent
