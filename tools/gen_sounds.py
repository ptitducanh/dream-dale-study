"""Synthesises Hearthvale's short sound effects (16-bit mono WAV) and writes assets/audio/sounds.json.

Run from the repo root:  py -3 -I -X utf8 tools/gen_sounds.py
Placeholder-quality but distinct: one sound per confirmed transfer kind, a longer one for a finished building
(design guide p.5, feedback budget).
"""

import json
import math
import os
import struct
import wave

import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from noisegen import Rand  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "assets", "audio")
RATE = 44100


def env(t, attack, decay):
    return min(1.0, t / attack) * math.exp(-t / decay) if attack > 0 else math.exp(-t / decay)


def tone(freqs, dur, attack=0.005, decay=0.15, wave_shape="sine", gain=0.5, glide=0.0):
    out = []
    for i in range(int(dur * RATE)):
        t = i / RATE
        s = 0.0
        for k, f in enumerate(freqs):
            f = f * (1.0 + glide * t)
            ph = 2 * math.pi * f * t
            s += (math.sin(ph) if wave_shape == "sine" else (1.0 if math.sin(ph) > 0 else -1.0) * 0.4) / len(freqs)
        out.append(s * env(t, attack, decay) * gain)
    return out


def noise(dur, decay, gain=0.5, lowpass=0.2, seed=1):
    r = Rand(seed)
    out, y = [], 0.0
    for i in range(int(dur * RATE)):
        t = i / RATE
        y += lowpass * ((r.random() * 2 - 1) - y)
        out.append(y * env(t, 0.002, decay) * gain * 3)
    return out


def mix(*parts):
    n = max(len(p) for p in parts)
    return [sum(p[i] for p in parts if i < len(p)) for i in range(n)]


def seq(*parts, gap=0.0):
    out = []
    for p in parts:
        out += p + [0.0] * int(gap * RATE)
    return out


def write(name, samples):
    path = os.path.join(OUT, name + ".wav")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(max(-1, min(1, s)) * 32000)) for s in samples))


def main():
    os.makedirs(OUT, exist_ok=True)
    write("chop", mix(noise(0.18, 0.04, 0.6, 0.35, 2), tone([140], 0.18, 0.002, 0.05, gain=0.6)))
    write("mine", mix(noise(0.2, 0.05, 0.5, 0.8, 3), tone([900, 1350], 0.25, 0.001, 0.06, gain=0.3)))
    write("pick", tone([660, 990], 0.12, 0.003, 0.05, gain=0.35, glide=0.8))
    write("drop", tone([300], 0.08, 0.002, 0.03, gain=0.35))
    write("coin", seq(tone([1320, 1980], 0.08, 0.002, 0.05, gain=0.35), tone([1760, 2640], 0.18, 0.002, 0.09, gain=0.35)))
    write("gem", seq(*[tone([f, f * 2], 0.09, 0.002, 0.08, gain=0.3) for f in (880, 1108, 1318, 1760)]))
    write("upgrade", seq(*[tone([f], 0.1, 0.004, 0.1, "square", 0.35) for f in (523, 659, 784)]))
    write("quest", seq(*[tone([f, f * 1.5], 0.14, 0.005, 0.12, gain=0.4) for f in (523, 659, 784, 1046)]))
    write("build", mix(seq(*[tone([f, f * 1.25, f * 1.5], 0.22, 0.01, 0.2, gain=0.45) for f in (392, 523, 659)], gap=0.02),
                       noise(0.5, 0.2, 0.2, 0.1, 4)))
    write("error", tone([110, 116], 0.25, 0.005, 0.15, "square", 0.3))
    table = {
        "chop": {"files": ["chop.wav"], "volume": 0.7, "pitch": [0.9, 1.1], "range": 25, "max": 3},
        "mine": {"files": ["mine.wav"], "volume": 0.6, "pitch": [0.9, 1.1], "range": 25, "max": 3},
        "pick": {"files": ["pick.wav"], "volume": 0.5, "pitch": [0.95, 1.1], "range": 25, "max": 3},
        "drop": {"files": ["drop.wav"], "volume": 0.45, "pitch": [0.9, 1.2], "range": 25, "max": 3},
        "coin": {"files": ["coin.wav"], "volume": 0.6, "max": 3},
        "gem": {"files": ["gem.wav"], "volume": 0.6, "max": 2},
        "upgrade": {"files": ["upgrade.wav"], "volume": 0.6, "max": 1},
        "quest": {"files": ["quest.wav"], "volume": 0.6, "max": 1},
        "build": {"files": ["build.wav"], "volume": 0.8, "range": 60, "max": 1},
        "error": {"files": ["error.wav"], "volume": 0.4, "max": 1},
    }
    with open(os.path.join(OUT, "sounds.json"), "w", encoding="utf-8") as f:
        json.dump(table, f, indent=1)
    print("sounds: %d written to %s" % (len(table), OUT))


if __name__ == "__main__":
    main()
