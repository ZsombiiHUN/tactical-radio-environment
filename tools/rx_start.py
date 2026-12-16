#!/usr/bin/env python3
"""Builds TRE's receive-start sounds (the sound a radio makes when a transmission starts). Run from repository root.

Two sets, chosen with the "Radio receive sound" setting:
- Tones: the v2 key-up sounds (01-squelch, 02-handset, 03-carrier, 04-short, 05-ptt WAV files), imported from a folder.
- Static: synthesized here, short static bursts and clicks per radio family:
    Civil    (BF-888S)              FM squelch break: a burst of receiver noise that dies as the carrier captures it
    Vintage  (PRC-77, SEM 52, SEM 70) slower tone-squelch unmute: a low thump, darker and longer noise, a 150 Hz squelch tone leak
    Modern   (PRC-152, PRC-148, PRC-117F) fast noise squelch: a crisp unmute and only a few ms of noise
    Digital  (PRC-343)              no FM noise at all: a few short codec blocks while the receiver locks on
    Secure   (any encrypted channel) crypto sync: a data preamble heard as buzzy hiss, then the sync beep

Usage: python tools/rx_start.py [folder with the v2 WAV files]
Without a folder only the Static set is written. Standard library only.
"""
import math
import random
import sys
import wave
from pathlib import Path

from squelch_tail import RATE, Biquad, acre_b64, wav_bytes

OUT = Path("addons/sys_sounds/sounds")
TARGET_RMS_DBFS = -18.0  # all receive sounds at one loudness, a little under the v2 originals (about -13.5 dBFS)
PEAK = 10 ** (-1 / 20)
TONES = {"Secure": "01-squelch", "Vintage": "02-handset", "Civil": "03-carrier", "Digital": "04-short", "Modern": "05-ptt"}


def filtered(samples, *specs):
    for kind, frequency, q in specs:
        f = Biquad(kind, frequency, q)
        samples = [f.process(x) for x in samples]
    return samples


def fm_noise(rng, count, low=300, high=3000):
    """FM discriminator noise: rises with frequency, band-limited like the radio's audio."""
    previous = 0.0
    out = []
    for _ in range(count):
        white = rng.uniform(-1.0, 1.0)
        out.append(white - 0.6 * previous)
        previous = white
    return filtered(out, ("hp", low, 0.5412), ("hp", low, 1.3066), ("lp", high, 0.5412), ("lp", high, 1.3066))


def thump(count, frequency, decay, delay=0.0):
    """Audio stage unmuting: a low, quickly dying half-wave."""
    out = []
    for i in range(count):
        t = i / RATE - delay
        out.append(math.sin(math.tau * frequency * t) * math.exp(-t / decay) if t > 0 else 0.0)
    return out


def gate(t, start, end, attack, release):
    if t <= start or t >= end:
        return 0.0
    return min(1.0, (t - start) / attack, (end - t) / release)


def render(kind):
    rng = random.Random({"Civil": 1, "Vintage": 2, "Modern": 3, "Digital": 4, "Secure": 5}[kind] + 880)
    if kind == "Civil":
        n = int(0.095 * RATE)
        noise, pop = fm_noise(rng, n), thump(n, 140, 0.006)
        # full noise until the carrier captures the discriminator (~30 ms), then it falls to a faint residual
        samples = [noise[i] * (min(1, i / 48) * (1.0 if i / RATE < 0.03 else 0.06 + 0.94 * math.exp(-(i / RATE - 0.03) / 0.012))) + 0.5 * pop[i]
                   for i in range(n)]
    elif kind == "Vintage":
        n = int(0.15 * RATE)
        noise, pop = fm_noise(rng, n, 250, 2400), thump(n, 90, 0.012, 0.004)
        samples = []
        for i in range(n):
            t = i / RATE
            body = min(1, t / 0.004) * (1.0 if t < 0.055 else 0.08 + 0.92 * math.exp(-(t - 0.055) / 0.02))
            tone = 0.18 * math.sin(math.tau * 150 * t) * gate(t, 0.0, 0.09, 0.01, 0.04)
            samples.append(0.8 * noise[i] * body + 0.9 * pop[i] + tone)
    elif kind == "Modern":
        n = int(0.06 * RATE)
        noise = fm_noise(rng, n, 400, 3200)
        click = filtered([1.0 if i == 0 else 0.0 for i in range(n)], ("hp", 900, 0.7), ("lp", 4000, 0.7))
        peak = max(map(abs, click))
        samples = [noise[i] * min(1, i / 24) * math.exp(-i / RATE / 0.006) + 0.35 * click[i] / peak + 0.04 * noise[i]
                   * gate(i / RATE, 0.0, 0.05, 0.002, 0.02) for i in range(n)]
    elif kind == "Digital":
        n = int(0.05 * RATE)
        grit = fm_noise(rng, n, 600, 3500)
        samples = []
        for i in range(n):
            t = i / RATE
            # four 4 ms codec frames with short gaps, each a slightly different coarse spectrum
            frame = int(t / 0.006)
            on = frame < 4 and (t % 0.006) < 0.004
            level = (0.9, 0.55, 0.7, 0.35)[frame] if frame < 4 else 0.0
            buzz = math.copysign(1.0, math.sin(math.tau * (700 + 260 * frame) * t))
            samples.append((0.6 * grit[i] + 0.25 * buzz) * level * (1.0 if on else 0.0))
        samples = filtered(samples, ("lp", 3800, 0.7))
    else:  # Secure
        n = int(0.3 * RATE)
        data = fm_noise(rng, n, 500, 3400)
        samples = []
        for i in range(n):
            t = i / RATE
            # preamble: wideband data heard as hiss with a ~60 Hz frame warble, then the sync beep
            preamble = data[i] * (0.75 + 0.25 * math.sin(math.tau * 62 * t)) * gate(t, 0.0, 0.15, 0.003, 0.004)
            beep = (math.sin(math.tau * 1400 * t) + 0.15 * math.sin(math.tau * 2800 * t)) * gate(t, 0.18, 0.27, 0.004, 0.008)
            samples.append(preamble + 0.7 * beep)
    return normalize(samples)


def normalize(samples):
    """One loudness for every receive sound, peaks kept under -1 dBFS; 10 ms of silence after, like the other radio sounds."""
    rms = math.sqrt(sum(x * x for x in samples) / len(samples))
    gain = min(10 ** (TARGET_RMS_DBFS / 20) / rms, PEAK / max(map(abs, samples)))
    return [x * gain for x in samples] + [0.0] * int(0.01 * RATE)


def import_tone(path):
    with wave.open(str(path)) as w:
        if (w.getnchannels(), w.getsampwidth(), w.getframerate()) != (1, 2, RATE):
            raise SystemExit(f"{path}: needs mono 16-bit {RATE} Hz")
        raw = w.readframes(w.getnframes())
    samples = [int.from_bytes(raw[i:i + 2], "little", signed=True) / 32768 for i in range(0, len(raw), 2)]
    return normalize(samples)


def write(name, samples):
    (OUT / f"{name}.b64").write_text(acre_b64(wav_bytes(samples)), encoding="ascii", newline="\n")
    print("written", OUT / f"{name}.b64")


if __name__ == "__main__":
    for kind in TONES:
        write(f"rx_static_{kind.lower()}", render(kind))
    if len(sys.argv) > 1:
        for kind, stem in TONES.items():
            write(f"rx_tones_{kind.lower()}", import_tone(Path(sys.argv[1]) / f"{stem}.wav"))
