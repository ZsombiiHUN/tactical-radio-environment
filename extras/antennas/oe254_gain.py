#!/usr/bin/env python3
"""Write the gain data of the OE-254/GRC antenna (addons/sys_antenna/binary/OE254_gain.aba).

Run from anywhere: python extras/antennas/oe254_gain.py

The other antennas were calculated with 4NEC2. The OE-254 is a biconical antenna on a mast, so this uses the pattern
of a centre-fed vertical dipole with the same height instead, plus the losses its manual allows:
  - Elements reach 2.4 m above and below the feed (TM 11-5985-357-13, fig. 1-1). A cone keeps its strongest lobe on
    the horizon over the whole band, so the electrical length stops growing at 5/8 wavelength.
  - VSWR 3.5:1 from 30 to 35 MHz and 3.0:1 up to 88 MHz (tabulated data), as mismatch loss.
  - Above 88 MHz the manual gives nothing. The loss added there (0.05 dB per MHz, 12 dB at most) is an estimate, so
    that the antenna gets steadily worse out of its band instead of going dead.
TRE takes the 3 dB of a perfect ground's mirror image off every antenna's gain, so they are added here, but not the
lobes a mirror image would cause: the propagation model calculates the ground itself.
"""
import math
import struct
from pathlib import Path

F_MIN, F_STEP, F_COUNT = 30, 2, 243     # up to 514 MHz, like the other multiband antennas
THETA_COUNT, PHI_COUNT, STEP = 19, 72, 5.0
HALF_LENGTH = 2.4                       # m
GROUND_IMAGE = 3.0                      # dB
SILENT = -1000.0


def pattern(theta, kl):
    s = math.sin(theta)
    return 0.0 if s < 1e-6 else (math.cos(kl * math.cos(theta)) - math.cos(kl)) / s


def loss(f):
    vswr = 3.5 if f < 35 else 3.0
    gamma = (vswr - 1) / (vswr + 1)
    return -10 * math.log10(1 - gamma ** 2) + min(max(f - 88, 0) * 0.05, 12)


def gains(f):
    """Vertical gain in dBi from the zenith to the horizon."""
    kl = 2 * math.pi * min(HALF_LENGTH * f / 299.792, 0.625)
    n = 2000
    total = sum(pattern((i + .5) * math.pi / n, kl) ** 2 * math.sin((i + .5) * math.pi / n) for i in range(n)) * math.pi / n
    out = []
    for i in range(THETA_COUNT):
        power = 2 * pattern(math.radians(i * STEP), kl) ** 2 / total
        out.append(max(10 * math.log10(power), -40) - loss(f) + GROUND_IMAGE if power > 1e-9 else -40.0)
    return out


def main():
    data = struct.pack("<fffIIIff", F_MIN, F_MIN + F_STEP * (F_COUNT - 1), F_STEP, F_COUNT, THETA_COUNT, PHI_COUNT,
                       STEP, STEP)
    for i in range(F_COUNT):
        f = F_MIN + i * F_STEP
        column = gains(f)
        data += b"".join(struct.pack("<2f", g, SILENT) for g in column) * PHI_COUNT
        if f in (30, 60, 88, 100, 150, 300, 514):
            print(f"{f} MHz: horizon {column[-1] - GROUND_IMAGE:.1f} dBi, 30 degrees up {column[12] - GROUND_IMAGE:.1f} dBi")
    path = Path(__file__).resolve().parents[2] / "addons/sys_antenna/binary/OE254_gain.aba"
    path.write_bytes(data)
    print(len(data), "bytes")


if __name__ == "__main__":
    main()
