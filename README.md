# ORRERY

<p align="center">
  <img src="docs/screenshots/boot.png" width="320" alt="ORRERY boot screen: a brass orrery seen a little from above, a golden sun, five rings round it with a planet on each, two of them lined up with the sun; THE PLANETS KEEP THE TIME">
  <img src="docs/screenshots/home.png" width="320" alt="HOME page: the sun in the middle, five dotted rings, a planet on each, a white line through two planets lined up with the sun; EVERY 12 BEATS; SYSTEM, PLANETS, SPEED, LINE UP">
</p>
<p align="center">
  <img src="docs/screenshots/planet.png" width="320" alt="EDIT PLANET 1 page: RINGS EVERY 1 BEAT, G5, a bar filling up to the next ring, its RESO TRIANGLE wave; ORBIT, DISTANCE, MASS, START">
  <img src="docs/screenshots/sun.png" width="320" alt="EDIT SUN page: IT HUMS C2, IT GLOWS, its SAW wave; LEVEL, GLOW, BRIGHT, SWELL">
</p>

> [!WARNING]
> Tested on a real FM-1, but use at your own risk.

ORRERY is a **clockwork solar system that plays music by itself** on the **M‑VAVE FM‑1**. Up to five planets go round
a sun. Each one **rings its note as it passes in front of you**: how long it takes to go round is **its rhythm**, how far
it is from the sun is **its note**, always on the scale you choose. Planets with different orbits make **polyrhythms**
that only come round again after a while, and when one planet **overtakes** another they line up with the sun: both ring
together, louder, and the sun glows. The keys play **a comet** over it all. The sound is **phase distortion**, as in
Casio's CZ synths. An *orrery*: the brass clockwork model of the planets, turned by a handle.

- **The sky turns at once**: switch it on and it plays. **SEL** stops the clockwork and starts it again; **hold SEL**:
  every planet back to its start.
- **9 systems** to start from: CLOCKWORK, LAPLACE (each orbit twice the one inside it, like Jupiter's moons), FIBONACCI,
  PRIMES, 3 AGAINST 4, OFFBEAT MOONS, SOLAR, KEPLER (the real sky's rule: it never comes round twice), GREAT YEAR.
- **Each planet**: ORBIT (1/2 beat to 32 beats, or KEPLER), DISTANCE (16 rings, each the next note of the scale), MASS,
  START, and its own wave. **On a PLANET page the keys tune it**: play a note and the planet moves to that ring.
- **Conjunctions**: LINE UP sets how hard planets that line up ring and how much the sun glows. The HOME page draws the
  line through them, and tells you how long until the sky repeats (EVERY 12 BEATS, NEVER TWICE).
- **The sun** hums the key's note low down and swells at every conjunction. **The comet** is yours: glide, a detuned
  tail, the ARP and the SEQ play it.
- **8 phase distortion waves**: SAW, SQUARE, PULSE, DOUBLE SINE, SAW PULSE and the three resonant ones. Each strike bends
  the wave bright, then it mellows.
- **The scale comes last, and can be switched off**: 49 scales, MAJOR PENT first, and **SPHERES**, the major scale in
  Pythagoras' pure fifths. PURE, CONCERT.
- A reverb from a room to a cathedral and a tempo echo; an LFO (VIBRATO, TIMBRE, **ORBITS**: the sky speeds up and slows
  down, SUN); the ARP (LATCH: hold ARP); a 32-step SEQ with 4 lanes of recorded knob moves; 8 sounds and 8 USER slots.
  Every button does what it says; one page each.
- **The planets play MIDI**: each one's note goes out as it rings, so the sky can play another synth too.
- **Dinghy inside**: MIDI clock sync (PLAY locks the sky to the beats), MIDI in and out, USB audio, FM‑1 Mirror, the
  backup page.

[Read the operator manual](docs/OPERATOR-MANUAL.md) · [Credits and licenses](LICENSING.md) · [Changelog](CHANGELOG.md)

**Version 0.0.1** builds as `orrery_0.0.1.fwsc` (on the `build` branch; a tagged release: `orrery-0.0.1.fwsc`). The
host tests and the sound check pass.

## Build

ORRERY builds like [Dinghy](https://github.com/zvenson/dinghy), the platform it is written on: Python 3 with Pillow,
the JieLi toolchain (`tools/get_toolchain.sh`) and three files of the JieLi AC79 SDK, then `sh build.sh` (macOS:
through Docker). `sh tests/run_host.sh` runs ORRERY on your computer: the screens as PNG, the sound as WAV;
`python3 tests/sound_check.py` checks the rhythms, the polyrhythms, the conjunctions, the clockwork, the tuning of the
rings and the comet, every sound and the worst case.
Every push to `main` builds the package on GitHub and leaves it on the `build` branch. A release is a pull request that
raises the version and adds to the changelog: merging it tags it and publishes the release.

## Credits

ORRERY is written on [Dinghy](https://github.com/zvenson/dinghy) by zvenson (its platform, MIDI clock sync, MIDI,
mirror and backup kit), which carries the [Felucca](https://github.com/hugelton/Felucca) and
[SLOOP](https://github.com/isod89/sloop-fm1) platform work. Its pages, the scales, the ARP, the SEQ and the motion lanes
come from [ROSIN](https://github.com/jaak-stjaaques/Rosin), and through it from
[SKIRL](https://github.com/jaak-stjaaques/Skirl), [LARSEN](https://github.com/jaak-stjaaques/Larsen),
[SINEFX](https://github.com/jaak-stjaaques/SineFx), [SWELL](https://github.com/jaak-stjaaques/Swell),
[LOOPHEADS](https://github.com/jaak-stjaaques/LOOPHEADS-public) and [BUOY](https://github.com/jaak-stjaaques/BUOY). The
screen font is [IBM Plex Mono](https://github.com/IBM/plex). The ideas belong to the clockmakers and the astronomers:
the Earl of Orrery's model, Kepler's third law, the Laplace resonance of Jupiter's moons, Pythagoras' music of the
spheres; and the phase distortion to Casio's CZ synths.

The firmware is distributed under [GPL-3.0-only](LICENSE). The [full credits](LICENSING.md) keep the upstream notices
and list the separately licensed assets.
