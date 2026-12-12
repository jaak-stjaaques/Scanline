# Changelog

## 0.0.2

- The boot page no longer says CLASSIC SERIES 01 at the top: only the thin line is left above the table.

## 0.0.1

The first SCANLINE, on Dinghy (taken from ORRERY 0.0.1's platform and pages): a wavetable synthesizer in the manner of
the early 1980s digital synths. See [the operator manual](docs/OPERATOR-MANUAL.md).

- **8 wavetables** of 64 waves each, computed (HARMONICS, RESONANT, PULSE, VOICES, ORGAN, SYNC, BELLS, DIGITAL).
- **The scan**: WAVE, SCAN (±63 waves), SCAN TIME, KEY SCAN; MODE STEPPED (the wave changes in steps you can hear),
  SMOOTH or RAW 8-BIT; a SUB an octave down.
- **YOURS, the ninth table, drawn by sweeping a knob**: on EDIT DRAW, PEN writes its wave into each row as a line runs
  down the table in DRAW TIME; FROM picks the table the PEN reads, BLUR smooths it. Saved with the sound.
- 6 voices; a 4-pole filter with resonance, its own envelope and key tracking; ADSR; GLIDE; HOLD on SEL.
- SPACE (reverb) and a tempo ECHO; an LFO (VIBRATO, WAVE, CUTOFF, VOLUME); the ARP with LATCH; the SEQ with 4 motion
  lanes; 48 scales; 8 factory sounds and 8 USER slots.
- **The classic look**, the first of a series: black, a grid of dots, small capitals in Inter, thin lines and one red;
  the table drawn as scan lines. It lives in `firmware/src/look.h`, for the next firmwares to share.
- MIDI in and out (CC 70 to 76 for WAVE, RESO, RELEASE, ATTACK, CUTOFF, SCAN, SCAN TIME), MIDI clock sync, USB audio,
  FM-1 Mirror, the backup page.
