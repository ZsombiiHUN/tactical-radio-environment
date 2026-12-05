#!/usr/bin/env python3
"""Generates TRE's squelch tail sound (TRE's own sound, GPLv3 like the rest of TRE).

When an analog FM transmission ends, the receiver hears a short burst of noise until its squelch closes
(roughly 5-100+ ms depending on the radio). This draws that burst: FM receiver noise, band-limited like the
radio's audio (about 300-3000 Hz), a quick onset, a short tail and the squelch closing.

Usage: python tools/squelch_tail.py <output .b64> [output .wav]
The .b64 file is in the format the sounds in addons/sys_sounds/sounds use (a base64 WAV in an SQF array).
Standard library only.
"""
import base64
import math
import random
import struct
import sys

RATE = 48000
DURATION = 0.14          # seconds of noise before the squelch closes
CLOSE = 0.004            # squelch closing fade
TARGET_RMS_DBFS = -19.0  # similar loudness to the click it replaces (about -17 dBFS)


class Biquad:
    def __init__(self, kind, frequency, q):
        w0 = 2 * math.pi * frequency / RATE
        cos_w, alpha = math.cos(w0), math.sin(w0) / (2 * q)
        if kind == "lp":
            b = ((1 - cos_w) / 2, 1 - cos_w, (1 - cos_w) / 2)
        else:
            b = ((1 + cos_w) / 2, -(1 + cos_w), (1 + cos_w) / 2)
        a0, a1, a2 = 1 + alpha, -2 * cos_w, 1 - alpha
        self.b = [x / a0 for x in b]
        self.a = (a1 / a0, a2 / a0)
        self.z1 = self.z2 = 0.0

    def process(self, x):
        y = self.b[0] * x + self.z1
        self.z1 = self.b[1] * x - self.a[0] * y + self.z2
        self.z2 = self.b[2] * x - self.a[1] * y
        return y


def generate():
    rng = random.Random(1944)
    filters = [Biquad("hp", 300, 0.5412), Biquad("hp", 300, 1.3066), Biquad("lp", 3000, 0.5412), Biquad("lp", 3000, 1.3066)]
    # FM discriminator noise rises with frequency; a first difference tilts white noise that way
    total = int((DURATION + CLOSE) * RATE)
    previous = 0.0
    samples = []
    for i in range(total):
        white = rng.uniform(-1.0, 1.0)
        tilted = white - 0.6 * previous
        previous = white
        x = tilted
        for f in filters:
            x = f.process(x)
        t = i / RATE
        onset = min(1.0, t / 0.003)
        body = 1.0 - 0.35 * (t / DURATION) if t < DURATION else 0.65
        close = 1.0 if t < DURATION else max(0.0, 1.0 - (t - DURATION) / CLOSE)
        samples.append(x * onset * body * close)
    rms = math.sqrt(sum(v * v for v in samples) / len(samples))
    gain = (10 ** (TARGET_RMS_DBFS / 20)) / rms
    samples = [max(-1.0, min(1.0, v * gain)) for v in samples]
    # 10 ms of silence after the close, like the other radio sounds
    samples += [0.0] * int(0.01 * RATE)
    return samples


def wav_bytes(samples):
    data = b"".join(struct.pack("<h", int(round(v * 32767))) for v in samples)
    header = b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVEfmt " + struct.pack("<IHHIIHH", 16, 1, 1, RATE, RATE * 2, 2, 16)
    return header + b"data" + struct.pack("<I", len(data)) + data


def acre_b64(wav):
    encoded = base64.b64encode(wav).decode("ascii")
    chunks = [encoded[i:i + 2048] for i in range(0, len(encoded), 2048)]
    lines = ["ACRE_B64_FILE = ["] + [f'    "{chunk}",' for chunk in chunks] + ['    ""', "];"]
    return "\n".join(lines) + "\n"


def main():
    if len(sys.argv) not in (2, 3):
        print(__doc__)
        return 2
    wav = wav_bytes(generate())
    with open(sys.argv[1], "w", encoding="ascii", newline="\n") as f:
        f.write(acre_b64(wav))
    if len(sys.argv) == 3:
        with open(sys.argv[2], "wb") as f:
            f.write(wav)
    print("written", sys.argv[1])
    return 0


if __name__ == "__main__":
    sys.exit(main())
