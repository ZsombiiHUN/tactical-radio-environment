#!/usr/bin/env python3
"""Bakes the filters of TRE's radio background band (extensions/src/ACRE2Core/RadioBackgroundData.cpp).

While a player transmits on a radio, the sound of their game goes out in the same TeamSpeak voice stream as their
voice, moved above it: voice 0-9 kHz, game sound shifted up to 11.75-15.3 kHz (single sideband, Weaver method).
Listeners take the two apart again: players near the talker hear only the voice (the game sound they hear
themselves), radios get voice and game sound. See RadioBackground.h.

Filters (48 kHz, elliptic, 0.1 dB ripple, 90 dB stop band (Weaver 80 dB), second-order sections):
  voiceLowPass     talker: voice above VOICE_CUT is removed, so it cannot reach the game sound band
  weaverLowPass    talker and listener: the Weaver modulator's I/Q low-pass, half the game sound band
  listenerLowPass  listener: voice taken out below LISTENER_CUT, the game sound band removed

Usage: python tools/background_bake.py <output RadioBackgroundData.cpp>
Needs numpy and scipy.
"""
import sys

import numpy as np
from scipy import signal

RATE = 48000
VOICE_CUT = 9000.0
LISTENER_CUT = 9500.0
BAND_LOW = 250.0
BAND_HIGH = 3800.0
SHIFT = 11500.0
RIPPLE_DB = 0.1
STOP_DB = 90.0
WEAVER_STOP_DB = 80.0  # steeper edges matter more here: rumble below the band stays out (DC -60 dB)


def design(order, cutoff, stop_db=STOP_DB):
    return signal.ellip(order, RIPPLE_DB, stop_db, cutoff / (RATE / 2), output="sos")


def emit(name, sos):
    lines = [f"// {len(sos)} sections: b0, b1, b2, a1, a2 (a0 = 1)",
             f"const double {name}[{len(sos)}][5] = {{"]
    for section in sos:
        b0, b1, b2, a0, a1, a2 = section
        assert abs(a0 - 1.0) < 1e-12
        lines.append("    {" + ", ".join(f"{v:.17g}" for v in (b0, b1, b2, a1, a2)) + "},")
    lines.append("};")
    return "\n".join(lines)


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 1
    half_band = (BAND_HIGH - BAND_LOW) / 2.0
    filters = {
        "kVoiceLowPass": design(10, VOICE_CUT),
        "kWeaverLowPass": design(10, half_band, WEAVER_STOP_DB),
        "kListenerLowPass": design(10, LISTENER_CUT),
    }
    for name, sos in filters.items():
        poles = np.abs(signal.sos2zpk(sos)[1])
        assert poles.max() < 1.0, name

    out = [
        "// Baked by tools/background_bake.py: do not edit by hand.",
        "#include \"RadioBackgroundData.h\"",
        "",
        "namespace tre {",
        "namespace dsp {",
        "namespace background {",
        "",
    ]
    for name, sos in filters.items():
        out.append(emit(name, sos))
        out.append("")
    out += ["} // namespace background", "} // namespace dsp", "} // namespace tre", ""]
    with open(sys.argv[1], "w", newline="\n") as file:
        file.write("\n".join(out))
    print(f"wrote {sys.argv[1]} (shift {SHIFT:.0f} Hz, band {BAND_LOW:.0f}-{BAND_HIGH:.0f} Hz)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
