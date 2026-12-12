# SCANLINE

<p align="center">
  <img src="docs/screenshots/boot.png" width="320" alt="SCANLINE boot screen: CLASSIC SERIES 01 on top; a table of 64 waves drawn as thin grey scan lines, one of them red, register marks at its corners; SCANLINE, WAVETABLE SYNTHESIZER">
  <img src="docs/screenshots/home.png" width="320" alt="HOME page: the HARMONICS table as 64 scan lines, the row a note is on red, an index on the right with the scan's way from 00 to 40; TABLE HARMONICS, WAVE 00, SCAN +40 WAVES, CUTOFF 2.5 KHZ">
</p>
<p align="center">
  <img src="docs/screenshots/wave.png" width="320" alt="EDIT WAVE page: the scan as stacked wave lines, from a sine in front to a bright wave at the back, the one a note is on red; under it the scan in time; SCAN TIME 406 MS, KEY SCAN OFF, MODE STEPPED, SUB OFF">
  <img src="docs/screenshots/draw.png" width="320" alt="EDIT DRAW page: YOURS as scan lines with a red line running down it, the PEN's wave on the right, PEN 18 in red; FROM HARMONICS, DRAW TIME 2.7 S, BLUR OFF; DRAWING ROW 41 / 64">
</p>

> [!WARNING]
> Tested on a real FM-1, but use at your own risk.

SCANLINE is a **wavetable synthesizer** for the **M‑VAVE FM‑1**, in the manner of the early 1980s digital synths. A
**table** is 64 short waves in a row. Every note starts on one of them and **scans** through the table, wave after
wave, **in steps you can hear**: a sound that changes as it plays, with that grainy 8‑bit digital edge. Then a warm
4‑pole **filter**, an envelope and a little space. Classic and easy: four knobs on each page, and the sound is there.

- **8 tables** of 64 waves: HARMONICS, RESONANT, PULSE, VOICES, ORGAN, SYNC, BELLS, DIGITAL.
- **The scan**: WAVE (where a note starts), SCAN (how far it travels, up or down the table), SCAN TIME, KEY SCAN
  (higher notes start further on); STEPPED, SMOOTH or RAW 8‑BIT; a SUB an octave down.
- **The ninth table is yours**: on the DRAW page you **draw your own wavetable by sweeping a knob**. Turn PEN and a
  line runs down the table, writing the wave the PEN is on into each row it passes. Sweep slowly, quickly, back and
  forth: that sweep becomes a table you can scan. It is saved with the sound.
- A 4‑pole filter with resonance, its own envelope and key tracking; ADSR; a room‑to‑hall reverb and a tempo echo; an
  LFO (VIBRATO, WAVE, CUTOFF, VOLUME); 6 voices; HOLD; the ARP (LATCH); a 32‑step SEQ with 4 lanes of recorded knob
  moves; 8 sounds and 8 USER slots.
- **A new look**: the first of the **classic series**. Black, a fine grid of dots, small capitals, thin lines and one
  colour; the table drawn as scan lines. The look lives in one file (`firmware/src/look.h`) for the next ones to share.
- **Dinghy inside**: MIDI clock sync, MIDI in and out, USB audio, FM‑1 Mirror, the backup page.

[Read the operator manual](docs/OPERATOR-MANUAL.md) · [Credits and licenses](LICENSING.md) · [Changelog](CHANGELOG.md)

**Version 0.0.1** builds as `scanline_0.0.1.fwsc` (on the `build` branch; a tagged release: `scanline-0.0.1.fwsc`).
The host tests and the sound check pass.

## Build

SCANLINE builds like [Dinghy](https://github.com/zvenson/dinghy), the platform it is written on: Python 3 with Pillow,
the JieLi toolchain (`tools/get_toolchain.sh`) and three files of the JieLi AC79 SDK, then `sh build.sh` (macOS:
through Docker). `sh tests/run_host.sh` runs SCANLINE on your computer: the screens as PNG, the sound as WAV;
`python3 tests/sound_check.py` checks the tuning, the scan (stepped and smooth), the drawing, HOLD, every sound and the
worst case. Every push to `main` builds the package on GitHub and leaves it on the `build` branch. A release is a pull
request that raises the version and adds to the changelog: merging it tags it and publishes the release.

## Credits

SCANLINE is written on [Dinghy](https://github.com/zvenson/dinghy) by zvenson (its platform, MIDI clock sync, MIDI,
mirror and backup kit), which carries the [Felucca](https://github.com/hugelton/Felucca) and
[SLOOP](https://github.com/isod89/sloop-fm1) platform work. Its scales, ARP, SEQ, motion lanes, reverb, echo and
limiter come from [ORRERY](https://github.com/jaak-stjaaques/Orrery), and through it from
[ROSIN](https://github.com/jaak-stjaaques/Rosin), [SKIRL](https://github.com/jaak-stjaaques/Skirl),
[LARSEN](https://github.com/jaak-stjaaques/Larsen), [SINEFX](https://github.com/jaak-stjaaques/SineFx),
[SWELL](https://github.com/jaak-stjaaques/Swell), [LOOPHEADS](https://github.com/jaak-stjaaques/LOOPHEADS-public) and
[BUOY](https://github.com/jaak-stjaaques/BUOY). The screen type is [Inter](https://github.com/rsms/inter). The idea
of the wavetable belongs to the early digital synths of around 1980; SCANLINE copies none of their tables, sounds or
panels: its waves are computed by `tools/gen_tables.py`.

The firmware is distributed under [GPL-3.0-only](LICENSE). The [full credits](LICENSING.md) keep the upstream notices
and list the separately licensed assets.
