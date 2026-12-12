# Changelog

## 0.0.1

The first ORRERY, on Dinghy (taken from ROSIN 0.0.1's platform and pages): a clockwork solar system that plays music
by itself. See [the operator manual](docs/OPERATOR-MANUAL.md).

- **The sky**: up to 5 planets go round a sun, each ringing its note as it passes in front. ORBIT (1/2 to 32 beats, or
  KEPLER: set by the distance) is its rhythm, DISTANCE (16 rings) its note on the scale, MASS how loud and long, START
  where it stands when the sky starts. It plays at power-on; **SEL** stops and starts the clockwork, **hold SEL** puts
  every planet back to its start.
- **9 systems**: CLOCKWORK, LAPLACE, FIBONACCI, PRIMES, 3 AGAINST 4, OFFBEAT MOONS, SOLAR, KEPLER, GREAT YEAR.
  **PLANETS** (1 to 5), **SPEED** (1/4 to 4 times the tempo).
- **Conjunctions**: when a planet overtakes another, both ring together, louder and brighter, and the sun glows.
  **LINE UP** sets how much. HOME draws the line through them and says how long until the sky repeats.
- **The sun**: a low hum on the key's note, swelling at conjunctions (LEVEL, GLOW, BRIGHT, SWELL).
- **The comet**: the keys' own voice, with GLIDE, a detuned TAIL and BRIGHT; the ARP and the SEQ play it.
- **Phase distortion** voices with 8 waves (SAW, SQUARE, PULSE, DOUBLE SINE, SAW PULSE, RESO SAW, RESO TRIANGLE, RESO
  TRAPEZOID); ENV: ATTACK, RING, DCW, DCW FALL.
- **On a PLANET page the keys tune it**: the planet moves to the ring nearest the key and rings it.
- **PLAY** puts the planets back at their start and keeps the sky on PLAY's beats (or a MIDI clock's).
- The LFO's targets: VIBRATO, TIMBRE, ORBITS, SUN. The ARP (LATCH), the SEQ and its motion lanes, 49 scales (MAJOR PENT
  first, and the new SPHERES), PURE, CONCERT, GLO's keys choosing the KEY, SPACE and a tempo ECHO, 8 sounds and 8 USER
  slots, as in ROSIN.
- MIDI: every planet's note goes out as it rings. CC 20 SPEED, 21 LINE UP, 22 DCW, 23 RING, 24 PLANETS, 80 the sky
  turns, 81 back to the start.
- The sound check: the rhythm of one planet, a polyrhythm, the conjunctions on and off, the clockwork stopping and
  starting, the tuning of the rings and of the comet, every sound and everything turned up at once under the limiter.
