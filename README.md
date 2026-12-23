# Frostz

![Frostz](docs/screenshots/frostz.png)

A **freezer for sound design** for Akai MPC standalones, by GreasyCratez. It keeps the last six seconds of what it
hears, and up to sixteen loops play from the stretch you pick on an XY pad, each at its own pitch, length and place in
the stereo field. Press Freeze and the moment stays.

One of the eight tools of the **Lab set** (Bandz, Combz, Swarmz, Orbitz, Frostz, Spiralz, Resonz, Shufflez): our own
takes on classic tape-studio sound-design techniques, asked for by a member of our Discord. The ideas are
classic; the code, numbers and drawings are our own (see [docs/DESIGN.md](docs/DESIGN.md)).

## Controls

Everything is on **one page**: sixteen controls in four Q-Link columns, and an XY pad.

| Column | Controls |
|---|---|
| **1. The region** | Position, Width, Loops, Pitch |
| **2. Spread** | Detune, Rand Pitch, Rand Dur, Stereo |
| **3. The loop** | Fade, Reverse, Scatter, Freeze |
| **4. The same on every Lab tool** | Wander, Glide, Mix, Level |

- **The XY pad** moves Position (left / right: where) and Width (up / down: how long). The two knobs and the pad always
  agree.
- **Position** picks the spot in the six-second memory: 0 % is the oldest, 100 % the newest. **Width** is the length of
  the stretch the loops play, 10 ms to 6 s. Until the memory has filled, the region stays inside what is recorded.
- **Loops** is the number of players, 2 to 16.
- **Pitch** is varispeed, -48 to +24 semitones: lower also means slower. **Detune** fans the players apart (100 % = from
  one semitone below to one above). **Rand Pitch** adds a random interval each time a loop comes round (100 % = up to an
  octave either way).
- **Rand Dur** adds up to 400 ms of extra length each time round. **Stereo** throws the loops left and right.
- **Fade** shapes each loop, from hard cuts to smooth swells. **Reverse** is the chance that a loop plays backwards.
- **Scatter** starts loops at random places inside the region; the loops get shorter to fit (half at 100 %).
- **Freeze** stops recording. With Freeze off the loops read the running memory: a cloud that trails what you play, and
  it goes quiet when you stop.
- **Glide** (0 to 30 s): pick another preset and every control morphs from where it is to the new preset, in the new
  preset's Glide time. A knob you turn by hand is never slowed down.
- **Wander** lets the pad's two controls drift slowly at random.
- **Mix** at 0 % gives back the input untouched. **Level** is the plugin's output.

## Programs

12: Still Frame, Held Breath, Ice Choir, Permafrost, Sub Glacier, Stuck Needle, Frost Grain, Crystal Shards, Mirror
Lake, Meltwater, Whiteout, Slow Drift. All start with Freeze off: play something, then press Freeze.

**MPC Sample (Knob FX)**: Position / Width / Mix, SHIFT: Pitch / Loops / Detune. The mapping has no Freeze knob, so on
the MPC Sample Frostz works as a live loop cloud.

## Install

Copy the folder `GreasyCratez - VST - Frostz` into a `VST2 Plugins` folder on a drive of the MPC. Needs **MPC OS
3.10.1 or later** with **Preferences -> Enhancements (Beta) -> Enable Enhancements and External Plugin Support** on. It
is an effect, so it also runs on the **MPC Sample** as Knob FX (firmware 1.4.0 or later; MIDI Config -> Dev
Enhancements (Beta) -> Custom Plug-In Support), installed through the microSD card in SD Card Access mode.

## Status

0.2.1 is the first public release, tested on an MPC Key 61 (MPC OS 3.11). It has not been tried on an MPC Sample or a
64-bit MPC. Passed on the PC: DSP tests (frozen pitch
measured, Freeze, level, pad jumps, worst case, every program rendered), stress test, host simulator, 32-bit and 64-bit
MPC builds validated, preset report, `level_check`, `wet_check` (0 FAIL), `knobfx_check`, `preview_ui`.
`wet_check` warns for three programs whose loudest 400 ms rises above the input when several loops land on the same
beat: Held Breath, Permafrost and Sub Glacier.
CPU: about 1.1 % of one PC core with 16 short loops; the cost on an MPC has not been measured.
Memory: two ring buffers, about 4 MB at 48 kHz.

Not implemented: more than 16 loops (too many for a 32-bit MPC), a choice of mono / stereo recording, reset-phase and
random-phase buttons, a drawing of your own audio on the pad (its waveform is a fixed picture), tempo sync, saving the
frozen sound with the project, a BENT page.

Build: `python tools/build_all.py`. Tests: `python tools/run_tests.py`.

## Changes

- **0.2.1**: first public release.

## Contact

Found a bug? Open an issue here with the plugin version, your MPC model and MPC OS version.
Anything else: [support@greasy.wtf](mailto:support@greasy.wtf). New releases and announcements:
[Discord](https://greasy.wtf/discord). Made something with it? We love being tagged:
[X @GreasyCratez](https://x.com/GreasyCratez) · [Instagram @greasy.wtf](https://instagram.com/greasy.wtf) ·
[Reddit u/GreasyCratez](https://www.reddit.com/user/GreasyCratez/),
or post it in #show-and-tell on [Discord](https://greasy.wtf/discord).
All GreasyCratez plugins: [greasy.wtf/cratez](https://greasy.wtf/cratez).

## Licence

MIT, (c) 2026 GreasyCratez. Fonts in `tools/fonts/` are under their own free licences, files beside them.
