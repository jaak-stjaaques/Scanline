# ORRERY operator manual

## The idea in one minute

<p align="center"><img src="screenshots/boot.png" width="320" alt="The boot screen: a brass orrery seen a little from above, a golden sun, five rings round it, a planet on each, two of them lined up with the sun; ORRERY, THE PLANETS KEEP THE TIME"></p>

An **orrery** is a clockwork model of the solar system: brass planets on arms, going round a sun, turned by gears.
ORRERY is one that **plays music by itself**.

- Up to **five planets** go round a **sun**. Every time a planet passes **in front of you**, it **rings its note**.
- How long a planet takes to go round (its **ORBIT**) is **its rhythm**. A planet that goes round in 1 beat rings on
  every beat; one that takes 3 beats rings every third beat. Put several in the sky and their rhythms weave together:
  that is a **polyrhythm**, and the sky only comes back to where it started after a while (the HOME page tells you
  how long: EVERY 12 BEATS).
- How far a planet is from the sun (its **DISTANCE**) is **its note**: near the sun is high, far away is low. The notes
  always come from the **scale** you choose, so they never clash.
- When one planet **overtakes** another, the two are lined up with the sun: a **conjunction**. Both ring together,
  louder, and the sun **glows**. That happens on beats you did not plan, and it is the surprise in the music.
- The **sun hums** a low note all the time, and swells when planets line up.
- The **keys play a comet**: a voice of your own, flying across the sky over the planets' music.
- The sound is **phase distortion**, the way Casio's CZ synths made sound in the 1980s: a plain wave bent so that it
  gets brighter. Each strike bends it hard, then it mellows.

```
 the SKY turns (SEL) at the TEMPO x SPEED
      │
      ├─► PLANET 1..5: ORBIT (its rhythm), DISTANCE (its note), MASS, START ─┐
      │        └─► one overtakes another: a CONJUNCTION (LINE UP) ─► the SUN glows
      │                                                                      │
      └─► the SUN: a low hum ────────────────────────────────────────────────┤
 keys / MIDI / ARP / SEQ ─► the COMET ───────────────────────────────────────┤
                         (every note through the SCALE, last)                ▼
                                                    phase distortion voices ─► SPACE ─► ECHO ─► LIMITER ─► out
```

**It plays at once.** Switch the FM-1 on and the sky is already turning. **SEL** stops it and starts it again.

## Why planets make rhythms

You do not need to know any music theory for this; just watch the HOME page.

- Two planets, one going round in **3 beats**, the other in **4**: the first rings on beats 0, 3, 6, 9, 12, the second
  on 0, 4, 8, 12. Together you hear 0, 3, 4, 6, 8, 9, 12, and then it all starts again. That is "3 against 4", a
  rhythm drummers practise for years. Here it simply happens.
- Change one planet to **5 beats** and the pattern only comes round again after 60 beats. With **KEPLER** orbits (the
  real sky's rule: a planet twice as far takes almost three times as long), it **never** quite comes round again.
- The planets **start** where their START puts them. All IN FRONT, they ring together on the first beat; spread out,
  the first beat is quieter and the pattern is a different one.
- A **conjunction** can happen **behind the sun** too: a fast planet catching up a slow one halfway round. With
  LINE UP on, both ring there, which adds notes between the beats.

## The first minute

1. Switch it on. The sky turns: three planets ring, the sun hums. On HOME you see them go round.
2. Turn knob 2 (**PLANETS**) up to 5: more planets, more rhythm.
3. Turn knob 1 (**SYSTEM**): CLOCKWORK, LAPLACE, FIBONACCI... each a different sky. The planets jump back to their
   start.
4. Play the keys: that is **the comet**, your own voice over the sky.
5. Press **EDIT**, then play a key: planet 1 moves to that note and rings it. Turn knob 1 (**ORBIT**): its rhythm.
6. Tap **SEL**: the sky stands still. Tap it again: it turns. **Hold SEL**: every planet back to its start.
7. **PRESETS** browses the 8 sounds. **SAVE** keeps yours in a USER slot.

## The buttons

| Button | What it does |
| --- | --- |
| **HOME** | SYSTEM, PLANETS, SPEED, LINE UP. The picture: the sky, a little from above. |
| **EDIT** | Seven pages (EDIT again to go round, or turn SELECT): **PLANET 1** to **PLANET 5**, **SUN**, **COMET**. On a PLANET page the keys tune that planet. |
| **ENV** | The planets' notes: ATTACK, RING, DCW, DCW FALL. |
| **FX** | SPACE (the size of the room), REVERB (how much), ECHO TIME, ECHO (how much, and how many repeats). |
| **LFO** | TARGET, RATE, DEPTH, SHAPE. LFO again: on / off. |
| **ARP** | The comet: PATTERN, RATE, RANGE, GATE. ARP again: on / off. **Hold ARP: LATCH**. |
| **SEQ** | The sequencer (comet notes) and the motion lanes. Hold SEQ: clear the notes. |
| **GLO** | KEY, SCALE, SCALE ON / OFF, PURE. GLO again: TEMPO, CONCERT, MIDI CH, SYNC. On GLO, the keys choose the KEY. |
| **SEL** | **The clockwork**: tap it, the sky stands still; tap again, it turns. **Hold it**: every planet back to its START (they ring at once). The SEL light is on while the sky turns, and winks as a planet rings. While recording notes with the transport stopped: a rest. |
| **OCT− / OCT+** | The keys' octave (−2 .. +2): the comet and the ARP. The planets stay where they are. |
| **PLAY** | Starts and stops the SEQ and the motion lanes. When it starts, every planet goes back to its START, and while it runs the sky keeps to its beats. |
| **REC** | Records notes into the SEQ, and with PLAY running, knob moves into the motion lanes. Hold REC: clear the motion. |

| Encoder | |
| --- | --- |
| **SELECT** | The EDIT page: PLANET 1 .. 5, SUN, COMET |
| **ALGORITHM** | The WAVE of the planet, the sun or the comet on the EDIT page |
| **PRESETS** | The sounds: 8 factory, 8 USER |

## HOME: the sky

<p align="center"><img src="screenshots/home.png" width="320" alt="HOME: the sun in the middle, five dotted rings round it, a planet on each, a white line from the sun through two lined-up planets; EVERY 12 BEATS; SYSTEM CLOCKWORK, PLANETS 5, SPEED THE TEMPO, LINE UP 50%"></p>

The picture is the sky seen a little from above. The **sun** is in the middle; the **rings** round it are the planets'
paths (squashed, because you look at them from the side). The front of each ring is at the bottom, nearest you: the
**dotted line** from the sun down to the bottom edge is where a planet rings. Planets behind the sun are dimmer. A
planet lights up as it rings; the sun grows and glows at a conjunction, and a **white line** from the sun shows which
planets just lined up. The comet, when you play it, flies across the top. Bottom left: how long until the whole sky is
back where it started (**EVERY 12 BEATS**), **NEVER TWICE** (it never quite comes round), or **STANDING STILL**.

- **SYSTEM**: a sky to start from (see [the systems](#the-systems)): every planet's orbit, distance and start.
  Turning it puts the planets back at their start. When you have changed a planet since, the name has a star:
  **CLOCKWORK\***.
- **PLANETS**: how many are in the sky, 1 to 5. Planet 1 is always the first in.
- **SPEED**: the sky against the tempo: **1/4 TEMPO** (four times slower) to **4 X** (four times faster). THE TEMPO:
  an orbit of 1 beat is one beat of the tempo (GLO 2).
- **LINE UP**: how hard conjunctions ring and how much the sun glows. **OFF**: planets that line up do nothing special,
  you only hear each planet's own rhythm.

## EDIT: a PLANET

<p align="center"><img src="screenshots/planet.png" width="320" alt="EDIT PLANET 1: RINGS EVERY 1 BEAT, its note G5, a bar filling up to its next ring; its wave RESO TRIANGLE drawn on the right; ORBIT 1 BEAT, DISTANCE RING 3 G5, MASS 50%, START IN FRONT"></p>

One page for each planet (EDIT or SELECT to go through them). On the left: how often it rings, its note, and a bar
that fills up until it next rings. On the right: its **wave** (ALGORITHM), drawn as it sounds when it is struck.

- **ORBIT**: how long it takes to go round, so **how often it rings**: 1/2 BEAT, 3/4 BEAT, 1, 1.5, 2, 2.5, 3, 4, 5,
  6, 7, 8, 9, 10, 11, 12, 13, 16, 24, 32 BEATS, or **KEPLER**: the distance sets it, as in the real sky (ring 1: half a
  beat; ring 4: 4 beats; ring 16: 32 beats). The value shows how long that is.
- **DISTANCE**: one of 16 rings round the sun, and **its note**: ring 16, the farthest, is the KEY's note low down
  (C3 in C); each ring nearer is the next note of the scale up. The value shows the ring and the note: **RING 3  G5**.
- **MASS**: a heavier planet is louder, rings a little longer and is drawn bigger.
- **START**: where it stands when the sky starts (SYSTEM, holding SEL, PLAY): **IN FRONT** (it rings at once),
  **1/4 ON** (a quarter of the way round already), **BEHIND THE SUN** (half way)... Moving the starts apart changes
  the pattern even with the same orbits.
- **ALGORITHM**: the planet's **WAVE** (see [the waves](#the-waves)).
- **The keys** on a PLANET page do not play the comet: the planet moves to the ring of the key's note (the nearest one)
  and rings it. A planet that is not in the sky yet (PLANETS) comes in.

If the page says **NOT IN SKY**, the planet is beyond PLANETS: turn PLANETS up on HOME, or play a key.

## EDIT: SUN

<p align="center"><img src="screenshots/sun.png" width="320" alt="EDIT SUN: IT HUMS C2, IT GLOWS, a glow bar; its wave SAW on the right; LEVEL 40%, GLOW 60%, BRIGHT 20%, SWELL 479 MS"></p>

The sun hums one low note all the time: the KEY's note, an octave under the farthest ring. It ties the music together.

- **LEVEL**: how loud it hums. 0: no sun.
- **GLOW**: how much a conjunction makes it swell and brighten. The bar on the left shows the glow now.
- **BRIGHT**: how bright it is when it is not glowing (its DCW).
- **SWELL**: how long the glow takes to die away: 26 ms to 9 s.
- **ALGORITHM**: its WAVE.

## EDIT: COMET

<p align="center"><img src="screenshots/comet.png" width="320" alt="EDIT COMET: KEYS PLAY IT, E4, OCTAVE 0, WITH A TAIL; its wave SAW PULSE on the right; LEVEL 70%, GLIDE 8 MS, TAIL +6 CENTS, BRIGHT 50%"></p>

The comet is **your** voice: the keys, MIDI notes, the ARP and the SEQ play it. It plays one note at a time, the
newest key; let go and it goes back to a key still held.

- **LEVEL**: how loud.
- **GLIDE**: how long it slides from one note to the next (OFF to 0.7 s), while the last note still sounds. From
  silence, a note starts on its own pitch.
- **TAIL**: a second wave a little out of tune, on the right: a wide, shimmering comet. OFF: one wave.
- **BRIGHT**: how bright it is (its DCW). Each new note starts brighter and mellows as the ENV's DCW FALL says.
- **ALGORITHM**: its WAVE.

## The waves

Phase distortion starts from a plain wave (a sine) and bends it as it plays: the more it is bent (the **DCW**), the
brighter it gets. Each wave is a different way of bending:

| Wave | Sounds like |
| --- | --- |
| **SAW** | a sine that becomes a bright saw: the classic CZ brass and strings |
| **SQUARE** | a sine that becomes a hollow square: clarinet, organ |
| **PULSE** | a thin, nasal pulse that gets narrower |
| **DOUBLE SINE** | a sine with its own echo an octave up: bells, glass |
| **SAW PULSE** | half saw, half flat: reedy, buzzy |
| **RESO SAW** | a resonant sweep, like a filter, fading along a saw |
| **RESO TRIANGLE** | the resonant sweep, softer at both ends: plucked, wooden |
| **RESO TRAPEZOID** | the resonant sweep, held: bright and singing |

## ENV: the planets

<p align="center"><img src="screenshots/env.png" width="320" alt="ENV PLANETS: a planet's note over three seconds, how loud (filled) and how bright (a line); ATTACK 6 MS, RING 930 MS, DCW 50%, DCW FALL 163 MS"></p>

How a planet's note sounds each time it rings. The picture: three seconds of one note, how loud (filled) and how
bright (the line).

- **ATTACK**: how fast it starts: 5 ms (a strike) to 1.7 s (a swell).
- **RING**: how long it rings on: from a short click to about 9 seconds. Heavier planets ring a little longer.
- **DCW**: how bright a strike is (how much the wave is bent). 0: a pure tone.
- **DCW FALL**: how long the brightness takes to fade. A short one gives a pluck; a long one, a bright bell.

Conjunctions strike a little brighter still.

## FX

<p align="center"><img src="screenshots/fx.png" width="320" alt="SPACE: the room's arch and the echo's repeats; SPACE 50%, REVERB 30%, ECHO TIME 1/8 D, ECHO 16%"></p>

**SPACE**: from a room to a cathedral (the reverb's size and its tail). **REVERB**: how much. **ECHO TIME** (1/16 to
1/2, at the tempo; D: dotted, one and a half) and **ECHO**: how much, and the more, the more repeats.

## LFO

<p align="center"><img src="screenshots/lfo.png" width="320" alt="LFO ON: a sine wave and a dot where the LFO is; TARGET VIBRATO, RATE 0.44 HZ, DEPTH 32%, SHAPE SINE"></p>

A slow wave that moves something by itself. **TARGET**: **VIBRATO** (every note wavers a little in pitch), **TIMBRE**
(every voice brighter and darker), **ORBITS** (the sky speeds up and slows down: the rhythms stretch and squeeze, like
an old clock), **SUN** (the sun swells and brightens). **RATE** 0.02 to 10 Hz, **DEPTH**, **SHAPE** (SINE, TRIANGLE,
SQUARE, RANDOM). LFO again: on / off.

With ORBITS, the sky does not keep to PLAY's beats while the LFO moves it.

## ARP

<p align="center"><img src="screenshots/arp.png" width="320" alt="ARP ON: IT PLAYS THE COMET, the three held notes as steps, the one sounding lit; PATTERN UP, RATE 1/16, RANGE 1 OCTAVE, GATE 60%"></p>

The ARP plays the keys you hold one after another, on the comet. **PATTERN** (UP, DOWN, UP DOWN, RANDOM, AS PLAYED),
**RATE** (1/4 to 1/32, at the tempo; T: triplets), **RANGE** (1 to 3 octaves), **GATE** (how long each note is). ARP
again: on / off.

**Hold ARP: LATCH** (the title says ARP  LATCH; it also turns the ARP on). Let go of the keys: the arpeggio goes on.
The next notes you play, once every key is up, start a new arpeggio. Hold ARP again: LATCH off. LATCH is saved with the
sound.

## SEQ and the motion lanes

<p align="center"><img src="screenshots/seq.png" width="320" alt="SEQ running: five notes and two motion lanes; RATE 1/16, GATE 60%, LENGTH 5 STEPS, MOTION AS RECORDED"></p>

**REC** with the transport stopped, then keys: notes for the comet, one step each (**SEL**: a rest). **REC** again:
done. **PLAY**: they play, round and round. With PLAY running and REC on, every knob you turn is recorded into one of
**4 motion lanes** and played back on every pass: record PLANETS going up and down, the SPEED, LINE UP, a planet's
DISTANCE... **RATE** (1/8, 1/16, 1/32), **GATE**, **LENGTH** (1 to 32 steps), **MOTION** (OFF, HALF, AS RECORDED,
DOUBLE, BACKWARDS). The SEQ and the motion are not saved with the sound.

**PLAY also sets the sky**: every planet goes back to its start, and the sky keeps to PLAY's beats (or a MIDI clock's)
as long as it runs.

## GLO: the key, the scale, PURE and CONCERT

<p align="center"><img src="screenshots/glo.png" width="320" alt="GLO: the key C and the scale MAJOR PENT on a keyboard, PURE lit; KEY C, SCALE MAJOR PENT, SCALE ON, PURE ON"> <img src="screenshots/glo2.png" width="320" alt="GLO 2: TEMPO 100 BPM, CONCERT A = 440, MIDI CH OMNI, SYNC AUTO"></p>

- **KEY**: the home note. The sun hums it, ring 16 is it, and every ring nearer the sun is the next note of the scale.
- **The keyboard on GLO chooses the KEY** (on the GLO pages only: the keys play no notes there). The planets retune,
  and the **SEQ and the ARP move with it**, by the nearest way. The footer says how far they moved.
- **SCALE**: 49 scales. It starts on **MAJOR PENT** (five notes, none of which clash with another: good for a sky that
  plays by itself). **SPHERES** is ORRERY's own: the major scale tuned the way Pythagoras tuned the "music of the
  spheres", in pure fifths. The rest are the classics, the modes, pentatonics, ragas, maqam-like, Japanese, just
  intonation...
- **SCALE ON / OFF**: ON, the rings are the scale's notes and every key plays the nearest note of the scale (no wrong
  notes); it is the very last step. **OFF**: the rings are two semitones apart, and every key plays exactly the note it
  is.
- **PURE**: every note tuned as a pure interval against the sun: no beating, a calm sound. OFF: the piano's tuning.
- **GLO 2**: **TEMPO** (the sky follows it), **CONCERT** (the whole instrument ±50 cents), **MIDI CH**, **SYNC**
  (AUTO: a MIDI clock leads; INTERNAL: ORRERY's own tempo).

## The systems

| System | Orbits (beats) | What you hear |
| --- | --- | --- |
| **CLOCKWORK** | 1, 2, 3, 4, 6 | everything lines up often: a steady, ticking machine |
| **LAPLACE** | 1, 2, 4, 8, 16 | each planet twice as slow as the one inside it, as Jupiter's moons Io, Europa and Ganymede are |
| **FIBONACCI** | 2, 3, 5, 8, 13 | each orbit the two before it added together: it takes 1560 beats to come round |
| **PRIMES** | 2, 3, 5, 7, 11 | no two orbits share a beat until they all meet again: the busiest polyrhythm |
| **3 AGAINST 4** | 3, 4, 6, 8, 12 | the classic cross-rhythm, and its doubles |
| **OFFBEAT MOONS** | 1/2, 3/4, 1.5, 3, 6 | fast moons, some starting behind the sun: off the beat |
| **SOLAR** | 1, 2.5, 4, 7, 32 | Mercury, Venus, Earth, Mars and Jupiter, roughly, spread round the sky |
| **KEPLER** | the distance decides | the real sky's rule: it never comes round twice |
| **GREAT YEAR** | 12, 13, 16, 24, 32 | slow: long gaps, rare conjunctions, the sun swelling |

A system is a starting point: change any planet afterwards (the name gets a star), and SAVE keeps your sky.

## The sounds

| | |
| --- | --- |
| **FIRST LIGHT** | CLOCKWORK, three planets: a resonant pluck, a saw, a bell. Where to start. |
| **LAPLACE** | Four planets doubling each other's orbits, resonant voices, a dotted echo. |
| **FIBONACCI SKY** | Five glass bells (DOUBLE SINE) on Fibonacci orbits, twice the tempo. |
| **PRIME NUMBERS** | Five square and pulse planets on prime orbits, short and bright, lining up hard. |
| **KEPLER'S DREAM** | The real sky's rule: slow swells, long rings, a cathedral, the orbits breathing (LFO). |
| **GREAT YEAR** | Slow orbits at four times the speed, a glowing resonant sun, long rings. |
| **OFFBEAT MOONS** | Fast moons off the beat, pulses and resonances, a dotted echo. |
| **COMET NIGHT** | Three planets in the background, a big resonant comet with a tail and a vibrato: play it. |

## Safe for your ears

The output goes through a DC blocker, a peak limiter and a soft ceiling at about −6 dB. The sound check
(`tests/sound_check.py`) plays everything turned up at once (five heavy planets ringing long, LINE UP, the sun glowing,
the comet with an arp, the room, the echo, the LFO): the peak stays under the ceiling. The HOME light comes on while the
limiter is pulling hard, and the level on the sound line turns red.

## MIDI

Notes in (on MIDI CH) play the comet; the keys go out. **Every planet's note goes out too**, as it rings (a short
note): plug ORRERY into another synth and the sky plays that as well. **CC 1** (mod wheel): LFO depth. **CC 20**: SPEED.
**CC 21**: LINE UP. **CC 22**: DCW. **CC 23**: RING. **CC 24**: PLANETS. **CC 80**: the sky (64 and up: it turns).
**CC 81**: every planet back to its start (64 and up). CC 7: the volume. Program change: the sound. Clock in: the tempo
and the transport (SYNC AUTO).
