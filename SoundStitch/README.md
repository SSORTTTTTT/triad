# Sound Stitch v1

The hit from one sound, the body from another, stitched in the middle. A separate plug-in from Triad, built the same
way (JUCE 8.0.12, AU + VST3 instrument, Apple Silicon `.pkg`).

- **Sound A (the hit)** and **Sound B (the body)**: drop a kick / snare / clap and an 808. Each is analysed when it
  loads: where it starts, where its click or snap ends, and its note (YIN pitch detection on the tail).
- **Auto-cut**: the hit keeps its first ~20 ms (its click and punch), the body starts after its own click; every cut
  lands on a zero crossing. Drag the cut lines (they snap to zero crossings; hold Alt / Option to place them freely),
  scroll or pinch to zoom down to single samples, or open **Trim** for the big view and the seam.
- **Key**: Auto puts both sounds in the key you pick (C to start, the octave nearest the 808); Manual moves each sound
  by semitones.
- **Auto-match volume**, **phase align** (the body moves by up to half a cycle so its wave lines up with the hit's),
  a crossfade at the seam, **Hit ↔ Body** balance, **Sub from / Mid from** (which sound the hit section's sub and
  mids come from), **Swap A / B**.
- **Effects** on Sound A, Sound B and the combined sound: Splitter L/H and L/M/H (each band its own chain),
  Distortion, Saturation, Waveshaper, Clipper, EQ (8 bands, EQ Eight style), Filter, Compressor, Multiband,
  Hyper / Dimension, Chorus, Flanger, Phaser, Bode, Delay, Reverb, Convolve, Utility.
- **Export**: drag the result to a DAW track, or Save sound (WAV 16 / 24 / 32-bit float). MIDI notes play it
  (C3 / note 60 = as rendered).
- **Colors & settings**: Sound A / B / combined colours with presets you can name and save; the interface uses the
  Triad theme system (Source/Triad/, copied from Triad as it is).

Build: `bash SoundStitch/Build-Mac.command` (or push to the `sound-stitch` branch: GitHub Actions builds, validates
and publishes the `.pkg` to the `ci-results-sound-stitch` branch). Tests: `SoundStitchTests` (engine, every effect,
saving, MIDI playback, interface snapshots).
