# Dr. Octavus

Polyphonic octave generator for the Akai MPC (Live III, MPC Key). Two octaves down, two up, each with its own level,
with Filter, Attack swell and Detune. Built for synth leads, organs and electric pianos.

- **Dry / -2 Oct / -1 Oct / +1 Oct / +2 Oct**: levels of the original and the four octave voices.
- **Filter**: low-pass on the octave voices (150 Hz to 12 kHz), to keep them smooth or sub-like.
- **Attack**: the octaves swell in after each new phrase instead of starting at once.
- **Detune**: up to 50 cents, up octaves go sharp and down octaves go flat, for a thicker sound.
- **Mode**: Smooth (about 22 ms latency, cleanest on chords) or Tight (about 15 ms, faster for leads).
- **Freeze** (Deep Freeze, like a freeze pedal): grabs the last fraction of a second of what you play and holds it as a
  smooth sustained loop. The octave voices sustain it too, and your live playing stays on top. **Freeze Mode**: Latch
  (tap to freeze, tap to release) or Moment(ary). **Release**: fade time after unfreezing (50 ms to 6 s). **Frz Level**: how much
  frozen sound is added at the original pitch.
- 15 presets. Uses about 1-2% of one core.
Note: effects get no MIDI on the MPC, so the plugin has no sustain-pedal input. Map a button on your controller to the Freeze parameter in the MPC's MIDI mapping (it lists all parameters); a mapped physical button was confirmed to work, and holding it freezes only while held. The on-screen Freeze Mode (Latch/Moment) switch in 1.1.0 does not change the sound; how the button behaves comes from the MPC's mapping.

Engine: a correlation-aligned jumping delay line, so chords work, not only single notes. Pitch tested to within 1 Hz.
The octave voices follow the input with a short delay and have some roughness on dense chords. This is normal for a polyphonic octaver.

MIT license.
