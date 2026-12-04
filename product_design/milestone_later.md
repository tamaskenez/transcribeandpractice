1. Finalize audio format support

- We only read audio formats.
- The supported audio formats must be stated in mediaio::get_supported_audio_read_formats
- We need to be able to read everything that JUCE can read
- I think we could add audiotoolbox to the FFMpeg options so CoreAudio will be selected for most
  formats.
- We can even disable FFMpeg options depending on the platform, disable the ones that system audio
  import supports. We trust CoreAudio. I think Window Media is not accessed by FFmpeg. On Linux
  there's no system media import.
- The open audio dialog box, which now should be open project should display the following filters:
  - Supported files (project file + supported audio files + supported video files when we have that)
  - All files
- We need to have tests for reading all audio formats. The tests should be:
  - generate a file with JUCE and read back with our medaio
  - for formats we JUCE doesn't support to write we need to supply a test dataset
  - We don't need to exercise the decoder, we only need to smoke-test our code works
  - We need to test all formats and extensions but don't need exhaustive tests over all dimensions
    (channels, bit-depth, integer/float, sample rate). But we need to test all options at least in
    one format.

2. Command line interface and launching a second instance

We have a single-process multi-window application on all platforms. Launching the application
while it's already running works differently on macOS and elsewhere, and user expectations differ.

- macOS: launching the app from the GUI (Dock, Finder, Launchpad) does the standard thing: the running
  app comes to the front with all its windows. If it has no windows (e.g. clicking the Dock icon),
  show the open/drag window.
- Windows, Linux: launching the app again from the GUI shows the open/drag window in the running
  process (bringing it to the front if it's already open). The new process exits after forwarding.
- Every platform: opening a file from outside the app opens a new session window in the running
  process. On macOS this arrives as the open-documents event (Finder double-click, drop on the Dock
  icon, `open file.wav`); on Windows and Linux as a new process with the path on the command line,
  which forwards it to the running instance (JUCE `anotherInstanceStarted`) and exits.

3. Test the program on big, slow to decode files and introduce asynchronous loading if neeed.

4. Implement proper save-on=close flows

When we close a session or quit the application, for all modified unsaved session we need to display
the Delete|Cancel|Save dialog.

Since we save continuously, only the never-saved, new sessions are unsaved.

5. Adapt MacOS semantic colors

SwiftUI already uses MacOS system colors.
Make the JUCE/MacOS Look&Feel follow the same colors, establish a mapping.
Export the current MacOS semantic colors (Dark&Light) into a C++ file and embed it into the JUCE
version so it can be used on Linux/Windows.

6. When loading audio files with more than 2 channels, provide a dialog box after loading for the user to choose which 2 channels they want to keep.