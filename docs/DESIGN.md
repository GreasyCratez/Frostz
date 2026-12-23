# Frostz: design notes

## Where the idea comes from

A Discord member asked (2026-12-21) for a set of classic tape-studio sound-design tools.
Frostz is our take on one idea: capture the recent input and replay several loops from a region of it.
The code, numbers, programs and drawings are our own.

## Ours, and the numbers we chose

- Memory: 6 s stereo. Position is a share of it; the region is Position +- Width/2, pushed inside what has been
  recorded (at least 0.25 s is assumed just after a reset).
- 2 to 16 players. A player's loop covers the region at its speed, so a lower pitch takes longer; one pass lasts 5 ms
  to 6 s.
- Detune 100 % = a fan of one semitone either side. Rand Pitch 100 % = one octave either way.
- Fade 0 .. 100 % = raised-cosine edges of 2 % .. 50 % of the loop.
- Added: **Reverse** (chance of a backwards pass) and **Scatter** (random start; the loop shortens by up to half so it
  stays in the region).
- Each player also sits a fixed 0 to 110 ms (at most a quarter of its loop) apart, so live loops do not all hit the
  same beat at once.
- Level: the sum is scaled by 0.84 / sqrt(loops x (1 - 1.25 x edge)), about 1.5 dB under the input, for headroom when
  loops meet.
- Stereo: an equal-power balance per pass, left and right in turn, over the source's own stereo.
- Moving the pad or Pitch: a loop whose region has moved by more than 15 % of its width (or 20 ms), changed length by
  about 30 %, or pitch by more than 0.4 st is crossfaded over 30 ms to a fresh one once it is 80 ms old.
- While recording, a player keeps clear of the write head; a fast one starts further back.
- Recording fades in over 5 ms when Freeze is released.
- No feedback path.

## The Lab shell (shared by the eight tools)

`src/lab_shell.h`: Level, the tool's twelve controls, Mix, Glide, Wander. Glide is a timed morph between presets, Wander a random drift of the pad's two controls only.

## Threads

None of our own. `prepare()` / `reset()` raise flags; `process()` does the work.

## The panel (0.2.0)

The owner asked for Strataz's white panel and its knobs, with colour coding (2026-12-22). `tools/lab_geom.py` places
everything, `lab_paint.py` prints the panel, `lab_plates.py` renders it in Blender (`tools/chassis/`), `lab_skin.py` adds
what moves. Columns A, B and C each have a colour: title tab, read-outs and lit key; column D is neutral on every tool.
A switch is a key cap that lights in its column's colour, with a lamp beside the word. The pad's picture is a drawing of
what the two pad controls do, not a meter; only the puck moves. The pad is 332 x 508 pixels (640 x 500 in 0.1.0).
