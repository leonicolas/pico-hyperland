#!/usr/bin/env python3
"""Generate HYPERLANE's music and sound effects as ProTracker MOD files.

usage: make_mod.py [OUT_DIR]        (default: music)

Writes racer.mod (an original 4-channel synth loop) and sfx.mod (the same
samples with a silent song, played when music is off so that PLAY
MODSAMPLE still works). Everything is synthesised here; no external audio.

Samples (engine/audio.inc depends on these numbers):
  1 kick  2 snare  3 bass  4 lead  5 engine (looped)  6 crash  7 boost
  8 beep  9 go
"""
import math
import os
import random
import struct
import sys

RATE = 16574          # Amiga PAL C-3 (period 214) playback rate
PERIODS = [           # ProTracker periods, C-1 .. B-3
    856, 808, 762, 720, 678, 640, 604, 570, 538, 508, 480, 453,
    428, 404, 381, 360, 339, 320, 302, 285, 269, 254, 240, 226,
    214, 202, 190, 180, 170, 160, 151, 143, 135, 127, 120, 113,
]
NOTE = {n: i for i, n in enumerate("C C# D D# E F F# G G# A A# B".split())}


def note(name):
    """'A-2' -> period."""
    n, o = name[:-2].rstrip("-"), int(name[-1])
    return PERIODS[(o - 1) * 12 + NOTE[n]]


def to8(xs, gain=1.0):
    out = bytearray()
    for x in xs:
        v = max(-1.0, min(1.0, x * gain))
        out.append(int(round(v * 127)) & 0xFF)
    if len(out) & 1:
        out.append(0)
    return bytes(out)


def env(i, n, attack=0.005):
    t = i / RATE
    a = min(1.0, t / attack) if attack else 1.0
    return a * (1 - i / n) ** 2


def kick():
    n = int(RATE * 0.25)
    ph, out = 0.0, []
    for i in range(n):
        f = 40 + 90 * math.exp(-i / (RATE * 0.03))
        ph += 2 * math.pi * f / RATE
        out.append(math.sin(ph) * env(i, n, 0.001))
    return to8(out)


def snare(rng):
    n = int(RATE * 0.18)
    return to8([(0.7 * (rng.random() * 2 - 1) + 0.4 * math.sin(2 * math.pi * 185 * i / RATE)) * env(i, n, 0.001) for i in range(n)], 0.9)


def wave_note(n_sec, cyc, shape, decay=True):
    """A tone whose cycle is 'cyc' samples (plays as C at period 214 when cyc=64)."""
    n = int(RATE * n_sec)
    out = []
    for i in range(n):
        p = (i % cyc) / cyc
        if shape == "saw":
            v = 2 * p - 1
        elif shape == "square":
            v = 1 if p < 0.5 else -1
        else:
            v = 1 if p < 0.25 else -1     # pulse
        out.append(v * (env(i, n) if decay else 1))
    return to8(out, 0.8)


def engine():
    cyc = 150                                 # ~110 Hz at 16574
    out = []
    for i in range(cyc * 4):
        p = (i % cyc) / cyc
        v = 0.6 * (2 * p - 1) + 0.3 * math.sin(4 * math.pi * p) + 0.2 * (1 if (i // (cyc // 2)) % 2 else -1)
        out.append(v)
    return to8(out, 0.8)


def crash(rng):
    n = int(RATE * 0.45)
    lp, out = 0.0, []
    for i in range(n):
        lp = lp * 0.6 + (rng.random() * 2 - 1) * 0.4
        out.append(lp * env(i, n, 0.001))
    return to8(out, 2.2)


def sweep(f0, f1, sec, shape="square"):
    n = int(RATE * sec)
    ph, out = 0.0, []
    for i in range(n):
        f = f0 + (f1 - f0) * i / n
        ph += f / RATE
        v = 1 if (ph % 1) < 0.5 else -1
        if shape == "sine":
            v = math.sin(2 * math.pi * ph)
        out.append(v * env(i, n, 0.002) ** 0.5)
    return to8(out, 0.7)


def samples():
    rng = random.Random(1234)
    return [
        ("kick", kick(), 64, None),
        ("snare", snare(rng), 48, None),
        ("bass", wave_note(0.45, 64, "saw"), 52, None),
        ("lead", wave_note(0.6, 64, "pulse"), 40, None),
        ("engine", engine(), 64, "all"),
        ("crash", crash(rng), 64, None),
        ("boost", sweep(250, 1300, 0.55), 64, None),
        ("beep", sweep(880, 880, 0.16), 64, None),
        ("go", sweep(1760, 1760, 0.45), 64, None),
    ]


def cell(smp=0, period=0, fx=0, arg=0):
    return bytes([(smp & 0xF0) | (period >> 8), period & 0xFF, ((smp & 0x0F) << 4) | fx, arg])


def song_patterns():
    """Four 64-row patterns: an original minor-key synth loop."""
    chords = [("A", "C", "E"), ("F", "A", "C"), ("C", "E", "G"), ("G", "B", "D")]
    rng = random.Random(77)
    pats = []
    for p in range(4):
        rows = []
        for r in range(64):
            ch = chords[(r // 16) % 4] if p != 3 else chords[(3 - r // 16) % 4]
            c1 = c2 = c3 = c4 = cell()
            # drums: kick on beats, snare on 2 and 4 (patterns 1+ only)
            if p > 0 or r >= 32:
                if r % 8 == 0 or (p == 2 and r % 16 == 14):
                    c1 = cell(1, note("C-2"))
                elif r % 8 == 4:
                    c1 = cell(2, note("C-2"))
            # bass: root on eighths, octave jump on the off-beat
            if r % 2 == 0:
                root = ch[0]
                c2 = cell(3, note(f"{root}-1" if r % 4 == 0 else f"{root}-2"), 0xC, 40)
            # lead: arpeggio over the chord, a melody line in pattern 2
            if p in (1, 2) and r % 2 == 0:
                tone = ch[(r // 2) % 3] if p == 1 else ch[rng.choice([0, 1, 2, 2])]
                if p == 2 and r % 8 == 6:
                    tone = None
                if tone:
                    c3 = cell(4, note(f"{tone}-3"), 0xC, 34 if r % 4 else 46)
            if p == 3 and r % 16 == 0:
                c3 = cell(4, note(f"{ch[0]}-2"), 0xC, 50)
            # echo of the lead on channel 4, one row later and quieter
            if p in (1, 2) and r % 2 == 1:
                prev = rows[-1][2]
                if prev[1] or prev[0] & 0x0F:
                    c4 = prev[:3] + bytes([18])
            rows.append((c1, c2, c3, c4))
        pats.append(b"".join(b"".join(cs) for cs in rows))
    return pats, [0, 1, 1, 2, 2, 3]


def write_mod(path, title, smps, pats, order):
    out = bytearray(title.encode()[:20].ljust(20, b"\0"))
    for i in range(31):
        if i < len(smps):
            name, data, vol, loop = smps[i]
            words = len(data) // 2
            rs, rl = (0, words) if loop == "all" else (0, 1)
            out += name.encode()[:22].ljust(22, b"\0") + struct.pack(">HBBHH", words, 0, vol, rs, rl)
        else:
            out += b"\0" * 22 + struct.pack(">HBBHH", 0, 0, 0, 0, 1)
    out += bytes([len(order), 127]) + bytes(order).ljust(128, b"\0") + b"M.K."
    for p in pats:
        out += p
    for _, data, _, _ in smps:
        out += data
    with open(path, "wb") as f:
        f.write(out)
    return len(out)


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(root, "music")
    os.makedirs(out_dir, exist_ok=True)
    smps = samples()
    pats, order = song_patterns()
    n = write_mod(os.path.join(out_dir, "racer.mod"), "hyperlane", smps, pats, order)
    silent = [b"".join(cell() for _ in range(256))]
    m = write_mod(os.path.join(out_dir, "sfx.mod"), "hyperlane sfx", smps, silent, [0])
    print(f"racer.mod {n} bytes, sfx.mod {m} bytes in {out_dir}")


if __name__ == "__main__":
    main()
