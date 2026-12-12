"""The soundtrack, synthesised from nothing: sea, warm pad, the ship going by,
a soft impact under the title, plucked notes for the racing links and a bell
chord when the mark locks. Run under Blender's Python: sound.py -- out.wav"""
import os
import sys
import wave
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
from common import FPS, HEX_LOCK, LAST, LINKS_A, LINKS_B, POWER_B, TITLE_IN, TITLE_UP  # noqa: E402

SR = 48000
DUR = LAST / FPS
N = int(DUR * SR)
t = np.arange(N) / SR
rng = np.random.default_rng(4)
T_SHIP, T_TITLE, T_LOCK = 89 / FPS, TITLE_UP / FPS, HEX_LOCK / FPS


def hz(semi):                       # semitones above D3
    return 146.83 * 2 ** (semi / 12)


def band(x, lo, hi, soft=0.35):
    """Band-pass with smooth log-frequency edges."""
    f = np.fft.rfftfreq(len(x), 1 / SR)
    lf = np.log2(np.maximum(f, 1))
    g = 1 / (1 + np.exp(-(lf - np.log2(lo)) / soft * 4)) / (1 + np.exp((lf - np.log2(hi)) / soft * 4))
    return np.fft.irfft(np.fft.rfft(x) * g, len(x))


def bump(c, up, down):
    return np.where(t < c, np.exp(-((t - c) / up) ** 2), np.exp(-((t - c) / down) ** 2))


def put(buf, at, sig, pan=0.0, gain=1.0):
    i = int(at * SR)
    n = min(len(sig), N - i)
    if n > 0 and i >= 0:
        a = (pan + 1) * np.pi / 4
        buf[0, i:i + n] += sig[:n] * gain * np.cos(a)
        buf[1, i:i + n] += sig[:n] * gain * np.sin(a)


def pad():
    """Slow strings: detuned partials with a gentle top, one chord per beat of the story."""
    out = np.zeros((2, N))
    chords = [(0.0, 2.9, (-12, -5, 0, 4, 9)), (2.9, 4.9, (-15, -8, -3, 2, 7)), (4.9, 6.9, (-19, -7, -3, 0, 5, 9)),
              (6.9, T_LOCK, (-17, -5, 2, 7, 9)), (T_LOCK, DUR, (-12, -5, 0, 4, 7, 14))]
    for a, b, notes in chords:
        e = np.clip((t - a + 0.35) / 0.7, 0, 1) * np.clip((b + 0.45 - t) / 0.9, 0, 1)
        e = np.sin(e * np.pi / 2) ** 2
        for k, s in enumerate(notes):
            for side in (0, 1):
                for c in (-7, 0, 6):
                    f = hz(s) * 2 ** ((c + (side - 0.5) * 3) / 1200)
                    ph = rng.uniform(0, 6.28)
                    for h in range(1, 8):
                        if f * h < 4200:
                            amp = 1 / h ** 1.75 * (1 - 0.35 * np.cos(2 * np.pi * 0.11 * t + k + h))
                            out[side] += e * amp * np.sin(2 * np.pi * f * h * t + ph * h) / (len(notes) ** 0.5)
    return out * (0.35 + 0.65 * np.clip(t / 5.5, 0, 1))


def bell(f, length=3.2, bright=1.0):
    x = np.arange(int(length * SR)) / SR
    s = sum(a * bright ** i * np.sin(2 * np.pi * f * r * x) * np.exp(-x * d) for i, (r, a, d) in enumerate(((1, 1, 1.5), (2.0, .45, 2.4), (3.01, .22, 3.6), (4.2, .10, 6))))
    return s * np.minimum(1, x / 0.004) * np.minimum(1, (length - x) / 0.2)


def pluck(f):
    x = np.arange(int(0.7 * SR)) / SR
    s = sum(np.sin(2 * np.pi * f * h * x) / h ** 1.5 * np.exp(-x * (5 + 3.2 * h)) for h in range(1, 7))
    return s * np.minimum(1, x / 0.003)


def boom(f0=46, length=2.2):
    x = np.arange(int(length * SR)) / SR
    ph = 2 * np.pi * (f0 * x + 34 * (1 - np.exp(-x * 11)) / 11)
    return np.sin(ph) * np.exp(-x * 2.1) * np.minimum(1, x / 0.006) * np.minimum(1, (length - x) / 0.2)


dry, wet = np.zeros((2, N)), np.zeros((2, N))
# the sea: two noises, opened and closed by the swell, sinking away as the camera climbs
for side in (0, 1):
    w = band(rng.standard_normal(N), 120, 900) + 0.5 * band(rng.standard_normal(N), 900, 4200)
    dry[side] += w / np.std(w) * (0.55 + 0.45 * np.sin(2 * np.pi * t / 2.6 + side * 0.7 - 1)) * np.interp(t, [0, 3.2, 5, DUR], [0.070, 0.055, 0.018, 0.012])
p = pad()
dry += p * 0.050
wet += p * 0.035
# the ship: a rushing band that drops in pitch as it passes from right to left
n1, n2, n3 = (band(rng.standard_normal(N), a, b) for a, b in ((700, 2600), (200, 800), (45, 170)))
late = 1 / (1 + np.exp(-(t - T_SHIP - 0.05) * 9))
rush = (n1 / np.std(n1)) * (1 - late) * 0.6 + (n2 / np.std(n2)) * (0.5 + 0.5 * late) + 1.2 * n3 / np.std(n3)
rush *= bump(T_SHIP, 0.42, 0.62) * 0.085
f = 118 - 46 * late
tone = sum(np.sin(2 * np.pi * np.cumsum(f * k) / SR) / k for k in (1, 2, 3)) * bump(T_SHIP, 0.5, 0.8) * 0.05
pan = np.interp(t, [T_SHIP - 0.5, T_SHIP + 0.8], [0.75, 0.25])
for side, g in ((0, np.cos(pan * np.pi / 2)), (1, np.sin(pan * np.pi / 2))):
    dry[side] += (rush + tone) * g * 1.3
    wet[side] += (rush + tone) * 0.25
# the letters breaking the water, then the landing
for side in (0, 1):
    s = band(rng.standard_normal(N), 1200, 6500)
    dry[side] += s / np.std(s) * bump(TITLE_IN / FPS + 0.75, 0.45, 0.55) * 0.016
put(dry, T_TITLE - 0.1, boom(), 0, 0.34)
put(wet, T_TITLE - 0.1, boom(), 0, 0.12)
for k, s in enumerate((12, 17, 21, 24)):
    put(dry, T_TITLE - 0.1 + k * 0.07, bell(hz(s)), (-0.5, 0.4, -0.2, 0.6)[k], 0.040)
    put(wet, T_TITLE - 0.1 + k * 0.07, bell(hz(s)), 0, 0.075)
# the links: quick notes that climb and cross the stereo field
climb = (2, 7, 9, 14, 9, 14, 16, 19, 14, 19, 21, 26, 21, 26)
step = (T_LOCK - LINKS_A / FPS) / len(climb)
for k, s in enumerate(climb):
    at = LINKS_A / FPS + k * step
    put(dry, at, pluck(hz(s)), 0.75 * np.sin(k * 1.9), 0.055 + 0.003 * k)
    put(wet, at, pluck(hz(s)), -0.5 * np.sin(k * 1.9), 0.060)
# the mark locks
put(dry, T_LOCK, boom(36.7, 2.9), 0, 0.42)
for k, s in enumerate((0, 7, 12, 16, 19, 24)):
    put(dry, T_LOCK + k * 0.035, bell(hz(s), 2.9), (-0.6, 0.5, -0.3, 0.3, -0.5, 0.6)[k], 0.052)
    put(wet, T_LOCK + k * 0.035, bell(hz(s), 2.9), 0, 0.085)
for k, s in enumerate((24, 28, 31, 36)):        # a last sparkle as the line lights up
    put(wet, POWER_B / FPS - 0.15 + k * 0.11, bell(hz(s), 2.0, 0.6), (-0.6, 0.6, -0.3, 0.4)[k], 0.030)
# one hall for everything
L = int(2.6 * SR)
x = np.arange(L) / SR
size = 2 ** int(np.ceil(np.log2(N + L)))
for side in (0, 1):
    ir = band(rng.standard_normal(L), 180, 5200) * np.exp(-x * 2.6) * np.minimum(1, x / 0.02)
    ir /= np.sqrt(np.sum(ir ** 2))
    dry[side] += 0.8 * np.fft.irfft(np.fft.rfft(wet[side], size) * np.fft.rfft(ir, size), size)[:N]
mix = np.stack([band(c, 24, 15000) for c in dry]) * np.clip(t / 0.5, 0, 1) * np.sin(np.clip((DUR - t) / 1.1, 0, 1) * np.pi / 2)
mix = np.tanh(mix / np.max(np.abs(mix)) * 1.35) / np.tanh(1.35) * 0.56
with wave.open(sys.argv[-1], 'wb') as w:
    w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR)
    w.writeframes((mix.T * 32767).astype('<i2').tobytes())
print('sound', DUR, 's')
