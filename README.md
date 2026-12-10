# Dr. Octavus

Polyphonic octave generator for the Akai MPC (Live III, MPC Key). Two octaves down, two up, each with its own level,
with Filter, Attack swell and Detune. Built for synth leads, organs and electric pianos.

- **Dry / -2 Oct / -1 Oct / +1 Oct / +2 Oct**: levels of the original and the four octave voices.
- **Filter**: low-pass on the octave voices (150 Hz to 12 kHz), to keep them smooth or sub-like.
- **Attack**: the octaves swell in after each new phrase instead of starting at once.
- **Detune**: up to 50 cents, up octaves go sharp and down octaves go flat, for a thicker sound.
- **Mode**: Smooth (about 22 ms latency, cleanest on chords) or Tight (about 15 ms, faster for leads).
- 13 presets. Uses about 1-2% of one core.

Engine: a correlation-aligned jumping delay line, so chords work, not only single notes. Pitch tested to within 1 Hz.
The octave voices follow the input with a short delay and have some roughness on dense chords. This is normal for a polyphonic octaver.

MIT license.
