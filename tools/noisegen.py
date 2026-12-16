"""Deterministic pseudo-random numbers and value noise (stdlib only)."""

import math

MASK32 = 0xFFFFFFFF


class Rand:
    """Small LCG: same sequence on every platform and Python version."""

    def __init__(self, seed):
        self.state = seed & MASK32

    def u32(self):
        self.state = (1664525 * self.state + 1013904223) & MASK32
        return self.state

    def random(self):
        return self.u32() / 4294967296.0

    def uniform(self, lo, hi):
        return lo + (hi - lo) * self.random()

    def randint(self, lo, hi):
        """Inclusive integer range."""
        return lo + int(self.random() * (hi - lo + 1))

    def choice(self, seq):
        return seq[self.randint(0, len(seq) - 1)]

    def shuffle(self, seq):
        for i in range(len(seq) - 1, 0, -1):
            j = self.randint(0, i)
            seq[i], seq[j] = seq[j], seq[i]


def clamp(v, lo=0.0, hi=1.0):
    return lo if v < lo else (hi if v > hi else v)


def lerp(a, b, t):
    return a + (b - a) * t


def smoothstep(edge0, edge1, x):
    if edge1 == edge0:
        return 0.0 if x < edge0 else 1.0
    t = clamp((x - edge0) / (edge1 - edge0))
    return t * t * (3.0 - 2.0 * t)


def hash01(ix, iy, seed):
    """Integer hash -> float in [0, 1)."""
    h = (ix * 374761393 + iy * 668265263 + seed * 1442695041) & MASK32
    h = ((h ^ (h >> 13)) * 1274126177) & MASK32
    h ^= h >> 16
    return h / 4294967296.0


def value_noise(x, y, seed=0):
    """Smooth 2D value noise in [0, 1]."""
    ix = math.floor(x)
    iy = math.floor(y)
    fx = x - ix
    fy = y - iy
    u = fx * fx * (3.0 - 2.0 * fx)
    v = fy * fy * (3.0 - 2.0 * fy)
    a = hash01(ix, iy, seed)
    b = hash01(ix + 1, iy, seed)
    c = hash01(ix, iy + 1, seed)
    d = hash01(ix + 1, iy + 1, seed)
    ab = a + (b - a) * u
    cd = c + (d - c) * u
    return ab + (cd - ab) * v


def fbm(x, y, octaves=4, seed=0, lacunarity=2.0, gain=0.5):
    """Fractal value noise in [-1, 1] (sum of signed octaves, normalised)."""
    amp = 1.0
    freq = 1.0
    total = 0.0
    norm = 0.0
    for o in range(octaves):
        total += amp * (value_noise(x * freq, y * freq, seed + o * 101) * 2.0 - 1.0)
        norm += amp
        amp *= gain
        freq *= lacunarity
    return total / norm if norm else 0.0


def fbm01(x, y, octaves=4, seed=0, lacunarity=2.0, gain=0.5):
    return 0.5 + 0.5 * fbm(x, y, octaves, seed, lacunarity, gain)
