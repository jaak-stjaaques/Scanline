# SCANLINE operator manual

## The idea in one minute

<p align="center"><img src="screenshots/boot.png" width="320" alt="The boot screen: CLASSIC SERIES 01 on top; a table of 64 waves drawn as thin grey scan lines, one of them red, register marks at its corners; SCANLINE, WAVETABLE SYNTHESIZER"></p>

A **wavetable** is a row of short waves, 64 of them, each a little different from the one before: a few harmonics at
the top of the table, a bright buzz at the bottom. SCANLINE plays a note on one of those waves and then **scans**:
it moves through the table, wave after wave, while the note sounds. So the sound **changes as it plays**.

- **WAVE** is where a note starts in the table, **SCAN** how far it travels (up or down), **SCAN TIME** how long that
  takes. That is most of the instrument.
- The scan moves **in steps**: you hear each new wave arrive, a little staircase in the sound. That is the grainy,
  8‑bit digital character of the first wavetable synths, around 1980. **MODE** can make it smooth, or rawer still.
- After the table comes a warm **4‑pole filter** with resonance, then an envelope, then a room and an echo.
- **The twist**: there is a ninth table, **YOURS**, and you **draw it by sweeping a knob**. On the DRAW page, turn
  **PEN**: a line runs down the table and writes, row by row, the wave the PEN is on. Your sweep becomes a table.
- Every screen is drawn the same way: the table as **thin scan lines**, one row a wave, and **red** where a note is.

```
 keys / MIDI / ARP / SEQ ─► 6 voices:
     the TABLE (8, or YOURS) ── read at WAVE, then SCAN waves further in SCAN TIME (STEPPED / SMOOTH / RAW 8-BIT)
          + SUB (an octave down) ─► 4-pole FILTER (CUTOFF, RESO, its ENV, KEY) ─► ENV (ATTACK .. RELEASE) ─┐
                                                                                                         ▼
                                                                    SPACE (reverb) + ECHO ─► LIMITER ─► out
```

**Classic and easy**: every page has four knobs, the sound is there at power‑on, and nothing you turn can hurt your
ears.

## The first minute

1. Switch it on and play a key: **FIRST SCAN**. Hold the key and listen to the sound brighten, step by step.
2. Turn knob 1 (**TABLE**): eight different tables. Turn knob 2 (**WAVE**): where the note starts.
3. Turn knob 3 (**SCAN**): how far it travels. Down to STILL, a single wave; below that, it scans backwards.
4. Turn knob 4 (**CUTOFF**): the filter.
5. Press **EDIT** three times to reach **DRAW**, then sweep knob 1 (**PEN**) slowly from left to right and back. A
   red line runs down the table, and the table you drew is now playing. **HOME** shows it.
6. **PRESETS** browses the 8 sounds. **SAVE** keeps yours, your drawing with it, in a USER slot.

## The buttons

| Button | What it does |
| --- | --- |
| **HOME** | TABLE, WAVE, SCAN, CUTOFF. The picture: the whole table. |
| **EDIT** | Three pages (EDIT again to go round, or turn SELECT): **WAVE**, **FILTER**, **DRAW**. |
| **ENV** | The loudness: ATTACK, DECAY, SUSTAIN, RELEASE. |
| **FX** | SPACE (a room to a hall), REVERB (how much), ECHO TIME, ECHO (how much, and how many repeats). |
| **LFO** | TARGET, RATE, DEPTH, SHAPE. LFO again: on / off. |
| **ARP** | PATTERN, RATE, RANGE, GATE. ARP again: on / off. **Hold ARP: LATCH**. |
| **SEQ** | The sequencer and the motion lanes: RATE, GATE, LENGTH, MOTION. Hold SEQ: clear the notes. |
| **GLO** | KEY, SCALE, SCALE ON / OFF, GLIDE. GLO again: TEMPO, CONCERT, MIDI CH, SYNC. On GLO, the keys choose the KEY. |
| **SEL** | **HOLD**: the notes you let go keep sounding; SEL again lets them go. With the ARP on, SEL is LATCH. While recording notes with the transport stopped: a rest. |
| **OCT− / OCT+** | The keys' octave, −2 .. +2. |
| **PLAY** | Starts and stops the SEQ and the motion lanes. |
| **REC** | Records notes into the SEQ, and with PLAY running, knob moves into the motion lanes. Hold REC: clear the motion. |
| **SAVE** | The sound into a USER slot (the one you are on, or the last one you used), with the table you drew. |

| Encoder | |
| --- | --- |
| **SELECT** | The EDIT page: WAVE, FILTER, DRAW |
| **ALGORITHM** | The TABLE, on any page |
| **PRESETS** | The sounds: 8 factory, 8 USER |

## HOME: the table

<p align="center"><img src="screenshots/home.png" width="320" alt="HOME: the HARMONICS table as 64 grey scan lines, bright on the left and fading to the right, the row a note is on red; on the right an index from 00 to 48 with a bracket from 00 to the red 40; TABLE HARMONICS, WAVE 00, SCAN +40 WAVES, CUTOFF 2.5 KHZ"></p>

The picture is the whole table: **64 rows, one wave each**, from wave 00 at the top to 63 at the bottom. Each row is
drawn as a scan line, bright where that wave is loud in its harmonics. The row a note is playing turns **red**, and
moves down (or up) the table as the note scans. On the right, the index: the bracket runs from WAVE to where the scan
ends.

- **TABLE**: one of the [eight tables](#the-tables), or **YOURS**.
- **WAVE**: where every note starts, 00 to 63.
- **SCAN**: how many waves a note travels while it sounds, +63 to −63. **STILL** stays on one wave.
- **CUTOFF**: the filter, from dark to **OPEN**.

## EDIT WAVE: the scan

<p align="center"><img src="screenshots/wave.png" width="320" alt="EDIT WAVE: the scan as stacked wave lines, from a sine in front to a bright wave at the back, the one a note is on red; under it a staircase of the scan in time; SCAN TIME 406 MS, KEY SCAN OFF, MODE STEPPED, SUB OFF"></p>

The waves the scan passes through, stacked one behind the other, the first in front. The one a note is on is red.
Under them, the scan in time: a **staircase**, each step a new wave.

- **SCAN TIME**: how long the scan takes, from an instant to many seconds.
- **KEY SCAN**: the higher you play, the further into the table a note starts (+), or the less far (−), in waves per
  octave. **OFF**: every note starts on WAVE.
- **MODE**: **STEPPED**, the wave changes in steps you can hear (the classic sound). **SMOOTH**, it fades from one wave
  to the next. **RAW 8-BIT**, the waves read exactly as they are stored, grainy and hard.
- **SUB**: a square an octave down, under the table.

## EDIT FILTER

<p align="center"><img src="screenshots/filter.png" width="320" alt="EDIT FILTER: the filter's response as a line across 100, 1K and 10K, flat, a small resonant bump, then falling away; a red mark where the filter envelope takes it; RESO 20%, ENV +1.8 OCT, DECAY 316 MS, KEY 50%"></p>

What the filter does to the sound: flat on the left, falling away above the CUTOFF, with a bump at the cutoff when
the resonance is up. The red mark and its dotted line show how far the filter's envelope opens it.

- **RESO**: the resonance. Turned up, the filter rings and whistles.
- **ENV**: how far the filter opens at the start of each note, in octaves above CUTOFF.
- **DECAY**: how quickly it closes again.
- **KEY**: the filter follows the keys: high notes brighter.

## EDIT DRAW: draw your own table

<p align="center"><img src="screenshots/draw.png" width="320" alt="EDIT DRAW: YOURS as scan lines with a red line running down it, the PEN's wave on the right, PEN 18 in large red figures; FROM HARMONICS, DRAW TIME 2.7 S, BLUR OFF; DRAWING ROW 41 / 64"></p>

This is SCANLINE's own idea. **Turn PEN**, and drawing begins: a red line runs down the table **YOURS**, from row 00 to
row 63, in **DRAW TIME**. Each row it passes gets **the wave the PEN is on at that moment**. So what you draw is the
**way you sweep the knob**:

- Sweep **slowly** from 00 to 63: a smooth table that brightens all the way down, like the factory ones.
- Sweep **quickly**, or **back and forth**: big jumps between rows, a table that steps and stutters when it scans.
- Hold the PEN **still**: the same wave for many rows, a plateau where the scan rests.

The picture shows YOURS on the left, and the PEN's wave large on the right. The footer counts the rows
(**DRAWING ROW 41 / 64**), then says **DRAWN: YOURS**. Turn PEN again to draw over it.

- **PEN**: the wave you are drawing with, 00 to 63.
- **FROM**: the table the PEN takes its waves from. Change it between two sweeps, or while you draw, and YOURS mixes
  waves of different tables.
- **DRAW TIME**: how long the line takes to run down the table, 0.5 to 8 seconds. Short: quick, rough gestures. Long:
  slow, careful ones.
- **BLUR**: smooths the table you drew, each row a little like its neighbours. OFF: every jump stays hard.

Drawing sets the TABLE to YOURS, so you hear it at once. YOURS is part of the sound: **SAVE** keeps it, and every USER
slot has its own.

<p align="center"><img src="screenshots/yours.png" width="320" alt="HOME with TABLE YOURS: the drawn table as scan lines, the red row at 40; TABLE YOURS, WAVE 00, SCAN +40 WAVES, CUTOFF 2.5 KHZ; DRAWN: YOURS"></p>

## ENV

<p align="center"><img src="screenshots/env.png" width="320" alt="ENV: the loudness envelope as a line, a quick rise, a fall to the sustain level, a long level stretch, then the release when the key goes up; the filter's envelope under it in red; ATTACK 6 MS, DECAY 787 MS, SUSTAIN 70%, RELEASE 127 MS"></p>

A note's loudness, from key down to after **KEY UP**. When the filter's ENV is on, its envelope is drawn in red under
it.

- **ATTACK**: how quickly it starts. **DECAY**: how quickly it falls to **SUSTAIN**, the level while you hold the key.
  **RELEASE**: how long it rings after you let go.

## FX: the space

<p align="center"><img src="screenshots/fx.png" width="320" alt="FX: on the left the reverb as a grey triangle of fine lines, on the right the echo as a white line and two red repeats getting shorter; SPACE 50%, REVERB 30%, ECHO TIME 1/8 D, ECHO 16%; FROM A ROOM TO A HALL"></p>

- **SPACE**: the size of the room, from a room to a hall. **REVERB**: how much of it you hear.
- **ECHO TIME**: 1/16 to 1/2 of a beat, at the tempo (D: dotted). **ECHO**: how loud, and how many repeats.

## LFO

<p align="center"><img src="screenshots/lfo.png" width="320" alt="LFO: VIBRATO; a slow sine wave across the picture with a red point where it is now; TARGET VIBRATO, RATE 0.44 HZ, DEPTH 32%, SHAPE SINE; LFO ON"></p>

- **TARGET**: **VIBRATO** (the pitch), **WAVE** (rocks the place in the table: a moving sound even on a held note),
  **CUTOFF** or **VOLUME**.
- **RATE**, **DEPTH**, **SHAPE** (SINE, TRIANGLE, SQUARE, RANDOM). The mod wheel sets the DEPTH too.

## ARP

<p align="center"><img src="screenshots/arp.png" width="320" alt="ARP: the held notes as short bars at their pitches, the one playing red; PATTERN UP, RATE 1/16, RANGE 1 OCTAVE, GATE 60%; ARP ON"></p>

Hold some keys: the ARP plays them one after another, at the tempo.

- **PATTERN**: UP, DOWN, UP DOWN, RANDOM, AS PLAYED. **RATE**: 1/4 to 1/32 (T: triplets). **RANGE**: 1 to 3 octaves.
  **GATE**: how long each note is.
- **Hold ARP** (or SEL, with the ARP on): **LATCH**, let go and it plays on.

## SEQ

<p align="center"><img src="screenshots/seq.png" width="320" alt="SEQ PLAY: the recorded notes as bars at their pitches, the one playing red; under it a CUTOFF lane, a line of recorded knob moves, a red playhead; RATE 1/16, GATE 60%, LENGTH 5 STEPS, MOTION AS RECORDED"></p>

**Notes**: press **REC** with the transport stopped and play the notes one by one (SEL adds a rest); REC again to
finish. **PLAY** plays them in a loop, at the tempo.

**Motion**: press **REC** while PLAY runs and **turn any knob**: the moves are recorded into a lane, and played back
every time round. Up to 4 lanes, drawn under the notes.

- **RATE**: 1/8, 1/16, 1/32. **GATE**. **LENGTH**: the notes recorded. **MOTION**: how the lanes play back: OFF, HALF,
  AS RECORDED, DOUBLE, BACKWARDS.
- **Hold SEQ**: clear the notes. **Hold REC**: clear the motion.

## GLO: key, scale and the instrument

<p align="center">
  <img src="screenshots/glo.png" width="320" alt="GLOBAL: a large red C, MAJOR, THE KEYS SNAP TO IT; a row of twelve squares, C red, the scale's notes white; KEY C, SCALE MAJOR, SCALE ON, GLIDE OFF">
  <img src="screenshots/glo2.png" width="320" alt="GLOBAL 2: the key and scale as on GLOBAL; TEMPO 120 BPM, CONCERT A = 440, MIDI CH OMNI, SYNC AUTO">
</p>

- **KEY**: the home note. **On the GLO pages the keyboard chooses the KEY** (the keys play no notes there); the SEQ
  and the ARP move with it, and the footer says how far.
- **SCALE**: 48 scales: the classics, the modes, pentatonics, ragas, maqam‑like, Japanese, just intonation...
  The twelve squares show its notes.
- **SCALE ON / OFF**: ON, every key plays the nearest note of the scale (no wrong notes). OFF, the keys play exactly
  the notes they are.
- **GLIDE**: each note slides from the last one.
- **GLOBAL 2** (GLO again): **TEMPO**, **CONCERT** (the whole instrument ±50 cents), **MIDI CH**, **SYNC** (AUTO: a
  MIDI clock leads; INTERNAL: SCANLINE's own tempo).

## The tables

| Table | From wave 00 to wave 63 |
| --- | --- |
| **HARMONICS** | a sine, then harmonic after harmonic joins in, up to a full, bright buzz |
| **RESONANT** | one harmonic stands out, and it climbs from the 2nd to the 31st: a filter sweep frozen into the waves |
| **PULSE** | a square that gets ever narrower, to a thin, nasal pulse |
| **VOICES** | sung vowels, one after another: a choir in a table |
| **ORGAN** | the drawbars pulled out one by one, from a soft flute to the full organ |
| **SYNC** | the sound of one oscillator synced to another, its pitch rising: the classic sync sweep |
| **BELLS** | metallic, bell‑like partials, ever more of them |
| **DIGITAL** | ever fewer bits, then folded over: the hard, broken digital end |
| **YOURS** | [the one you draw](#edit-draw-draw-your-own-table) |

## The sounds

| | |
| --- | --- |
| **FIRST SCAN** | HARMONICS, scanning 40 waves up: the plain sound. Where to start. |
| **DIGITAL BASS** | DIGITAL with a SUB, a short scan, a resonant filter that snaps shut, a little glide. |
| **VOX PAD** | VOICES, scanning slowly and smoothly through the whole table, a slow attack, vibrato, a hall. |
| **SYNC LEAD** | SYNC, a scan that goes further on high notes (KEY SCAN), glide, vibrato, a dotted echo. |
| **ORGAN 82** | ORGAN, standing still on one wave, the LFO rocking the drawbars gently. |
| **BELL GRID** | BELLS, scanning backwards from the brightest wave, no sustain, a long ring in the room. |
| **STEPPED SWEEP** | RESONANT, scanning the whole table in steps you can count, played by the ARP up and down. |
| **YOUR LINES** | YOURS, already drawn: four sweeps through four tables. Draw over it. |

## Safe for your ears

The output goes through a DC blocker, a peak limiter and a soft ceiling. The sound check
(`tests/sound_check.py`) plays the worst case (six voices at once, the scan and the filter open, the resonance and the SUB
up, the room, the echo and the LFO): the peak stays under the ceiling.

## MIDI

Notes in (on MIDI CH) play SCANLINE; the keys go out. Pitch bend, **CC 1** (the mod wheel: the LFO's depth), **CC 7**
(the volume), program change (the sound), all notes off. **CC 70**: WAVE. **CC 71**: RESO. **CC 72**: RELEASE.
**CC 73**: ATTACK. **CC 74**: CUTOFF. **CC 75**: SCAN. **CC 76**: SCAN TIME. Clock in: the tempo and the transport
(SYNC AUTO).
