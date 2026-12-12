#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""SCANLINE's sound check: the firmware on the computer (the host build), driven through the FM-1's panel.

  python3 tests/sound_check.py

  KEYS      every key, a plain sine (HARMONICS wave 00, the scan still, the filter open): the pitch against the key
  SCAN      HARMONICS, SCAN all the way up: a held note starts as a sine and ends bright (the scan travels)
  STEPPED   the same scan, STEPPED: the wave changes in steps (the sound jumps); SMOOTH: it glides
  DRAW      YOURS drawn with the PEN on the brightest wave: a note on YOURS turns from a sine into that wave
  HOLD      SEL: the notes let go keep sounding; SEL again: they end
  SOUNDS    every factory sound, a phrase: LEVEL (RMS while it plays), PEAK, DC
  WORST     everything up: six voices, the resonance high, the sub, the space, the echo, the LFO
  LATCH     hold ARP: the arpeggio goes on once the keys are let go
  TRANSPOSE a key pressed on the GLO page moves the KEY, and the SEQ with it
A scenario FAILS when PEAK > 17500 (the soft ceiling sits at 16000), the DC > 300, a pitch is off by more than 4 cents,
a sound is silent, or something above does not happen. The WAVs: build/host/check/."""
import array
import math
import subprocess
import sys
import wave
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build/host/check"
BIN = OUT / "dinghy"
FS = 44100

OCT_DN, OCT_UP, FX, SEL, ENV, LFO, EDIT, GLO, HOME, SAVE, ARP, SEQ, PLAY, REC = range(14)
E_SEL, E_ALG, K1, K2, K3, K4, E_PRE = range(7)
FACTORY = ["FIRST SCAN", "DIGITAL BASS", "VOX PAD", "SYNC LEAD", "ORGAN 82", "BELL GRID", "STEPPED SWEEP", "YOUR LINES"]
fails = []


def build():
    OUT.mkdir(parents=True, exist_ok=True)
    subprocess.run(["cc", "-O2", "-Wall", "-Wno-unused-function", "-DDINGHY_HOST", '-DAPP_VER="check"',
                    "-Ifirmware/hal", "-Ifirmware/src", "-Ifirmware/gen", "-o", str(BIN), "firmware/src/dinghy.c"],
                   cwd=ROOT, check=True)


def run(name, lines, end):
    script = OUT / f"{name}.txt"
    script.write_text("\n".join(lines + [f"{end} end"]) + "\n")
    subprocess.run([str(BIN), str(OUT / name), str(script)], cwd=ROOT, check=True, capture_output=True, text=True)
    with wave.open(str(OUT / f"{name}.wav")) as w:
        a = array.array("h", w.readframes(w.getnframes()))
    return a[0::2]


def rms(x):
    return math.sqrt(sum(v * v for v in x) / len(x)) if x else 0.0


def seg(a, t0, t1):
    return a[int(t0 * FS):int(t1 * FS)]


def bright(x):
    """how much top there is: the RMS of the first difference against the RMS"""
    d = [x[i] - x[i - 1] for i in range(1, len(x))]
    return rms(d) / max(1.0, rms(x))


def freq(x):
    """The frequency of a clean tone: upward zero crossings, interpolated."""
    c = []
    for i in range(1, len(x)):
        if x[i - 1] < 0 <= x[i]:
            c.append(i - 1 + (-x[i - 1]) / (x[i] - x[i - 1]))
    return (len(c) - 1) * FS / (c[-1] - c[0]) if len(c) > 2 else 0.0


def cents(f, midi):
    return 1200 * math.log2(f / (440 * 2 ** ((midi - 69) / 12))) if f > 0 else 9999.0


def check(ok, what):
    print(("  ok    " if ok else "  FAIL  ") + what)
    if not ok:
        fails.append(what)


# DRY: no reverb, no echo
DRY = ["100 btn 2", f"120 enc {K2} -50", f"140 enc {K4} -50", "200 btn 8"]
# PLAIN: a sine. HOME: WAVE 00, SCAN still, CUTOFF open; EDIT FILTER: RESO 0, ENV 0
PLAIN = DRY + [f"220 enc {K3} -40", f"240 enc {K4} 40",
               "300 btn 6", "320 btn 6", f"340 enc {K1} -50", f"360 enc {K2} -50", "400 btn 8"]


def keys():
    print("KEYS")
    lines, t = list(PLAIN), 1000
    for k in range(27):
        lines += [f"{t} keys {1 << k}", f"{t + 400} keys 0"]
        t += 500
    a = run("keys", lines, t + 200)
    worst = 0.0
    for k in range(27):
        t0 = 1.0 + k * 0.5
        c = cents(freq(seg(a, t0 + 0.12, t0 + 0.38)), 53 + k)
        worst = max(worst, abs(c))
        if abs(c) > 4:
            print(f"    key {k}: {c:+.1f} cents")
    check(worst <= 4, f"27 keys F3..G5 within {worst:.1f} cents of the piano")


def scan_run(name, mode_turn):
    # SCAN all the way up (63 waves), SCAN TIME up (a slow scan: 3.5 s), MODE (EDIT WAVE)
    lines = PLAIN + [f"500 enc {K3} 63", f"600 enc {E_SEL} -5", f"620 enc {K1} 15"] + ([f"640 enc {K3} {mode_turn}"] if mode_turn else [])
    lines += ["700 btn 8", "1000 keys 0x80", "5000 keys 0"]
    return run(name, lines, 5500)


def scan():
    print("SCAN")
    a = scan_run("scan", 0)
    b0, b1 = bright(seg(a, 1.02, 1.07)), bright(seg(a, 4.5, 4.9))
    check(b1 > 2.5 * b0, f"a held note on HARMONICS: brightness {b0:.3f} at the key, {b1:.3f} at the end of the scan")


def stepped():
    print("STEPPED")
    # (the brightness of each 4 periods of the scan: STEPPED holds still between its steps, SMOOTH moves every time)
    def still(a):
        per = FS / 261.6256
        b, t = [], 1.05 * FS
        while t + 4 * per < 4.0 * FS:
            b.append(bright(a[int(round(t)):int(round(t + 4 * per))]))
            t += 4 * per
        d = [abs(y - x) / x for x, y in zip(b, b[1:])]
        return sum(1 for v in d if v < 0.002) / len(d)
    st, sm = still(scan_run("stepped", 0)), still(scan_run("smooth", 1))
    check(st > 0.4 and sm < 0.2, f"STEPPED: the wave holds still between its steps {st * 100:.0f}% of the time, SMOOTH {sm * 100:.0f}%")


def draw():
    print("DRAW")
    base = PLAIN + ["500 btn 8", f"520 enc {K1} 8"]          # HOME: TABLE YOURS (as it starts: HARMONICS, straight)
    before = run("draw0", base + ["1500 keys 0x80", "2500 keys 0"], 3200)
    # EDIT DRAW: DRAW TIME short, then PEN up to 63 (the brightest wave): the line runs down YOURS
    drawn = run("draw1", base + ["600 btn 6", "620 btn 6", f"660 enc {K3} -50", f"700 enc {K1} 63",
                                 "1400 btn 8", "1500 keys 0x80", "2500 keys 0"], 3200)
    b0, b1 = bright(seg(before, 1.7, 2.3)), bright(seg(drawn, 1.7, 2.3))
    check(b1 > 3 * b0 and rms(seg(drawn, 1.7, 2.3)) > 300,
          f"YOURS, row 00: a sine before ({b0:.3f}), the PEN's wave after the drawing ({b1:.3f})")


def hold():
    print("HOLD")
    base = PLAIN
    held = run("hold", base + ["800 btn 3", "1000 keys 0x80", "1300 keys 0", "3000 btn 3"], 4500)
    a, b = rms(seg(held, 2.0, 2.8)), rms(seg(held, 4.0, 4.4))
    check(a > 300 and b < a / 20, f"SEL: the note let go sounds on (RMS {a:.0f}), SEL again: it ends ({b:.0f})")


def measure(name, a, t0, t1):
    s = seg(a, t0, t1)
    lev, peak, dc = rms(s), max(abs(v) for v in a), sum(s) / max(1, len(s))
    ok = peak <= 17500 and abs(dc) <= 300 and lev > 300
    check(ok, f"{name:14s} LEVEL {lev:6.0f}  PEAK {peak:6d}  DC {dc:+5.0f}")


def sounds():
    print("SOUNDS")
    phrase = [0x80, 0x880, 0x4880, 0x80000, 0x4000, 0x200, 0x80]
    for i, name in enumerate(FACTORY):
        lines = [f"100 enc {E_PRE} {i}"] if i else []
        t = 1000
        for k in phrase:
            lines += [f"{t} keys {k}"]
            t += 450
        lines += [f"{t} keys 0"]
        a = run(f"sound{i}", lines, t + 3000)
        measure(name, a, 1.0, t / 1000 + 1)


def worst():
    print("WORST")
    lines = [f"200 enc {K3} 63", f"220 enc {K4} 40",                                 # HOME: SCAN up, CUTOFF open
             "300 btn 6", f"320 enc {K4} 50",                                       # EDIT WAVE: SUB up
             "340 btn 6", f"360 enc {K1} 50", f"380 enc {K2} 50",                   # FILTER: RESO, ENV up
             "400 btn 4", f"420 enc {K1} -50", f"440 enc {K3} 50",                 # ENV: ATTACK short, SUSTAIN up
             "500 btn 2", f"520 enc {K1} 50", f"540 enc {K2} 50", f"560 enc {K4} 50",   # FX up
             "600 btn 5", "620 btn 5", f"640 enc {K1} 2", f"660 enc {K3} 50",       # LFO: CUTOFF, deep
             "700 btn 8", "1000 keys 0x1248A92"]
    a = run("worst", lines + ["7000 keys 0"], 10000)
    measure("EVERYTHING", a, 1.5, 7.0)


def peak_hz(x, lo=200, hi=700):
    """The strongest frequency between lo and hi (Goertzel, 1 Hz apart, the peak interpolated; no numpy)."""
    x = list(x)
    n = len(x)
    w = [0.5 - 0.5 * math.cos(2 * math.pi * i / (n - 1)) for i in range(n)]
    x = [v * wi for v, wi in zip(x, w)]

    def power(f):
        c = 2 * math.cos(2 * math.pi * f / FS)
        s1 = s2 = 0.0
        for v in x:
            s1, s2 = v + c * s1 - s2, s1
        return s1 * s1 + s2 * s2 - c * s1 * s2

    best = max(range(lo, hi), key=power)
    y0, y1, y2 = (math.log(power(best + d) + 1e-9) for d in (-1, 0, 1))
    return best + 0.5 * (y0 - y2) / (y0 - 2 * y1 + y2)


def latch():
    print("LATCH")
    base = PLAIN + ["800 btn 10", "850 btn 10"]
    on = run("latch", base + ["1100 btndown 10", "1900 btnup 10", f"2000 keys {1 << 12}", "2300 keys 0"], 4500)
    off = run("nolatch", base + [f"2000 keys {1 << 12}", "2300 keys 0"], 4500)
    a, b = rms(seg(on, 3.0, 4.2)), rms(seg(off, 3.0, 4.2))
    check(a > 300 and b < a / 50, f"hold ARP: the ARP plays on after the keys are let go (RMS {a:.0f}; unlatched: {b:.0f})")


def transpose():
    print("TRANSPOSE")
    lines = PLAIN + ["900 btn 11", f"950 enc {K2} 10", "1000 btn 13", f"1100 keys {1 << 12}", "1200 keys 0",
                     "1300 btn 13", "1400 btn 12", "3000 btn 7", f"3100 keys {1 << 21}", "3200 keys 0"]
    a = run("transpose", lines, 5200)
    f0, f1 = peak_hz(seg(a, 2.2, 2.6)), peak_hz(seg(a, 4.2, 4.6))
    c = 1200 * math.log2(f1 / f0)
    check(abs(c - 200) < 10, f"a key on GLO (D, the key was C): the SEQ from {f0:.1f} Hz to {f1:.1f} Hz, {c:+.0f} cents (want +200)")


build()
keys()
scan()
stepped()
draw()
hold()
sounds()
worst()
latch()
transpose()
print("\n" + ("ALL PASSED" if not fails else f"{len(fails)} FAILED"))
sys.exit(1 if fails else 0)
