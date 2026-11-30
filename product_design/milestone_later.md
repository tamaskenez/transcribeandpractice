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
