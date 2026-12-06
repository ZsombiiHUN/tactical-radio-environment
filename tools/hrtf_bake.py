#!/usr/bin/env python3
"""Bakes TRE's HRTF table (extensions/src/ACRE2Core/HrtfData.cpp) from a SOFA HRIR file.

Source data: SADIE II database, subject D1 (Neumann KU100 dummy head), 48 kHz, 256 taps:
    https://www.york.ac.uk/sadie-project/database.html
    D1_HRIR_SOFA.zip -> D1_48K_24bit_256tap_FIR_SOFA.sofa
    Copyright 2018, University of York, licensed under the Apache License, Version 2.0.
    Reference: C. Armstrong, L. Thresh, D. Murphy, G. Kearney, "A Perceptual Evaluation of Individual and
    Non-Individual HRTFs: A Case Study of the SADIE II Database", Applied Sciences 8(11) 2029, 2018.

What it does with every measured direction:
  1. Interaural time difference (ITD): difference of the two ears' group delay at 250-1000 Hz, where the
     ITD matters most.
  2. Each ear made minimum phase (real cepstrum) and cut to TAPS samples with a short fade-out.
     The delay is removed from the filters and applied separately at runtime (ITD), so neighbouring
     directions can be blended without comb filtering. The minimum-phase filters keep a little low-frequency
     delay difference of their own, which is taken out of the stored ITD.
  3. Resampled onto a regular grid (azimuth AZ_STEP degrees, elevation EL_STEP degrees) by blending the
     nearest measured directions.
  4. Made left/right symmetric (left ear at azimuth a averaged with the right ear at -a). Only the left
     ear is stored; the right ear at azimuth a is the left ear at -a.
  5. Normalised: the average power over all directions in the voice band (200-8000 Hz) is 0.5 per ear,
     so the two ears together carry the same power as the constant-power stereo panning it replaces.

Usage: python tools/hrtf_bake.py <D1_48K_24bit_256tap_FIR_SOFA.sofa> <output HrtfData.cpp>
Needs numpy, scipy and h5py.
"""
import sys

import h5py
import numpy as np
from scipy import signal

RATE = 48000
TAPS = 96          # 2 ms per ear after minimum phase conversion
AZ_STEP = 5        # degrees
EL_STEP = 10       # degrees, -90..90
FADE = 16          # samples of half-cosine fade at the end of each filter
NEIGHBOURS = 3
ITD_LOW = 250.0      # Hz: ITD measured as the low-frequency group delay difference
ITD_HIGH = 1000.0


def minimum_phase(h, nfft=8192):
    spectrum = np.fft.fft(h, nfft)
    log_magnitude = np.log(np.maximum(np.abs(spectrum), 1e-9))
    cepstrum = np.fft.ifft(log_magnitude).real
    fold = np.zeros(nfft)
    fold[0] = 1.0
    fold[1:nfft // 2] = 2.0
    fold[nfft // 2] = 1.0
    return np.fft.ifft(np.exp(np.fft.fft(cepstrum * fold))).real


def low_frequency_delay(h):
    """Median group delay (samples) of an impulse response between ITD_LOW and ITD_HIGH Hz."""
    frequencies = np.linspace(ITD_LOW, ITD_HIGH, 32)
    _, delay = signal.group_delay((h, 1.0), w=frequencies, fs=RATE)
    return float(np.median(delay))


def measure_itd(left, right):
    """Samples by which the left ear lags the right ear at low frequencies (positive: source on the right)."""
    return low_frequency_delay(left) - low_frequency_delay(right)


def unit_vectors(azimuth_deg, elevation_deg):
    az = np.radians(azimuth_deg)
    el = np.radians(elevation_deg)
    return np.stack([np.cos(el) * np.cos(az), np.cos(el) * np.sin(az), np.sin(el)], axis=-1)


def main():
    if len(sys.argv) != 3:
        print(__doc__)
        return 1
    sofa = h5py.File(sys.argv[1], "r")
    rate = float(sofa["Data.SamplingRate"][:][0])
    if rate != RATE:
        print(f"expected {RATE} Hz data, got {rate}")
        return 1
    irs = np.asarray(sofa["Data.IR"][:], dtype=np.float64)          # (M, 2, N): receiver 0 = left ear
    positions = np.asarray(sofa["SourcePosition"][:], dtype=np.float64)  # azimuth (deg, ccw = left), elevation, distance
    receivers = np.asarray(sofa["ReceiverPosition"][:]).reshape(2, 3)
    if not (receivers[0, 1] > 0 > receivers[1, 1]):
        print("receiver 0 is expected to be the left ear (positive y)")
        return 1

    count = irs.shape[0]
    measured = np.zeros((count, 2, TAPS))
    itds = np.zeros(count)
    captured = []
    fade = 0.5 * (1.0 + np.cos(np.linspace(0.0, np.pi, FADE)))
    for i in range(count):
        itds[i] = measure_itd(irs[i, 0], irs[i, 1]) / RATE
        for ear in range(2):
            full = minimum_phase(irs[i, ear])[:irs.shape[2]]
            cut = full[:TAPS].copy()
            captured.append(np.sum(cut ** 2) / max(np.sum(full ** 2), 1e-20))
            cut[-FADE:] *= fade
            measured[i, ear] = cut
    print(f"{count} directions, energy kept in {TAPS} taps: min {min(captured) * 100:.2f} %, "
          f"mean {np.mean(captured) * 100:.2f} %")
    # The minimum-phase filters keep a small low-frequency delay difference of their own (the shadowed ear's
    # filter rises later). Take it out of the stored ITD so filters + ITD together give the measured ITD.
    residual = np.array([measure_itd(measured[i, 0], measured[i, 1]) / RATE for i in range(count)])
    print(f"measured ITD range {itds.min() * 1e6:.0f} .. {itds.max() * 1e6:.0f} us, "
          f"left in the filters up to {np.abs(residual).max() * 1e6:.0f} us")
    itds -= residual
    print(f"stored ITD range {itds.min() * 1e6:.0f} .. {itds.max() * 1e6:.0f} us")

    measured_vectors = unit_vectors(positions[:, 0], positions[:, 1])
    az_steps = 360 // AZ_STEP
    el_steps = 180 // EL_STEP + 1
    grid_left = np.zeros((el_steps, az_steps, TAPS))
    grid_right = np.zeros((el_steps, az_steps, TAPS))
    grid_itd = np.zeros((el_steps, az_steps))
    worst = 0.0
    for e in range(el_steps):
        elevation = -90 + e * EL_STEP
        for a in range(az_steps):
            azimuth = a * AZ_STEP
            target = unit_vectors(azimuth, elevation)
            angles = np.degrees(np.arccos(np.clip(measured_vectors @ target, -1.0, 1.0)))
            nearest = np.argsort(angles)[:NEIGHBOURS]
            worst = max(worst, angles[nearest[0]])
            weights = 1.0 / (angles[nearest] + 0.05) ** 2
            weights /= weights.sum()
            grid_left[e, a] = np.tensordot(weights, measured[nearest, 0], axes=1)
            grid_right[e, a] = np.tensordot(weights, measured[nearest, 1], axes=1)
            grid_itd[e, a] = np.dot(weights, itds[nearest])
    print(f"grid {el_steps} x {az_steps}, farthest grid point from a measurement {worst:.2f} deg")

    # Left/right symmetry: left ear at azimuth a pairs with the right ear at azimuth -a.
    mirror = [(-a) % az_steps for a in range(az_steps)]
    table = 0.5 * (grid_left + grid_right[:, mirror, :])
    itd_table = 0.5 * (grid_itd - grid_itd[:, mirror])

    # Diffuse-field normalisation in the voice band, area weighted (cos elevation, small weight at the poles).
    spectrum = np.abs(np.fft.rfft(table, 1024, axis=-1)) ** 2
    frequencies = np.fft.rfftfreq(1024, 1.0 / RATE)
    band = (frequencies >= 200.0) & (frequencies <= 8000.0)
    band_power = spectrum[..., band].mean(axis=-1)
    elevations = np.radians(-90 + np.arange(el_steps) * EL_STEP)
    area = np.maximum(np.cos(elevations), np.sin(np.radians(EL_STEP / 4)))[:, None] * np.ones((1, az_steps))
    mean_power = np.sum(band_power * area) / np.sum(area)
    table *= np.sqrt(0.5 / mean_power)

    front = band_power[9, 0] * 0.5 / mean_power
    side_near = band_power[9, 90 // AZ_STEP] * 0.5 / mean_power
    side_far = band_power[9, 270 // AZ_STEP] * 0.5 / mean_power
    print(f"voice band power per ear: front {10 * np.log10(front):.1f} dB, "
          f"side near ear {10 * np.log10(side_near):.1f} dB, far ear {10 * np.log10(side_far):.1f} dB")

    peak = np.abs(table).max()
    scale = peak / 32767.0
    quantised = np.round(table / scale).astype(np.int16)

    with open(sys.argv[2], "w", newline="\n") as out:
        out.write("// Generated by tools/hrtf_bake.py - do not edit.\n")
        out.write("//\n")
        out.write("// Head-related impulse responses from the SADIE II database, subject D1 (Neumann KU100), 48 kHz.\n")
        out.write("// Copyright 2018, University of York. Licensed under the Apache License, Version 2.0:\n")
        out.write("// http://www.apache.org/licenses/LICENSE-2.0\n")
        out.write("// https://www.york.ac.uk/sadie-project/database.html\n")
        out.write("// Changed by tools/hrtf_bake.py: minimum phase, cut to 2 ms, resampled to a regular grid,\n")
        out.write("// made left/right symmetric, normalised and quantised.\n\n")
        out.write('#include "HrtfData.h"\n\n')
        out.write("namespace tre {\nnamespace dsp {\nnamespace hrtf {\n\n")
        out.write(f"static_assert(kTaps == {TAPS} && kAzimuthSteps == {az_steps} && kElevationSteps == {el_steps}, "
                  "\"HrtfData.h does not match the baked table\");\n\n")
        out.write(f"const float kFilterScale = {scale:.9e}f;\n\n")
        out.write("// Interaural time difference in seconds, [elevation][azimuth]; positive: the left ear hears it later.\n")
        out.write("const float kItd[kElevationSteps * kAzimuthSteps] = {\n")
        flat_itd = itd_table.reshape(-1)
        for i in range(0, len(flat_itd), 8):
            out.write("    " + ", ".join(f"{v:.6e}f" for v in flat_itd[i:i + 8]) + ",\n")
        out.write("};\n\n")
        out.write("// Left ear minimum-phase filters, [elevation][azimuth][tap], multiplied by kFilterScale.\n")
        out.write("const int16_t kFilters[kElevationSteps * kAzimuthSteps * kTaps] = {\n")
        flat = quantised.reshape(-1)
        for i in range(0, len(flat), 16):
            out.write("    " + ",".join(str(int(v)) for v in flat[i:i + 16]) + ",\n")
        out.write("};\n\n")
        out.write("} // namespace hrtf\n} // namespace dsp\n} // namespace tre\n")
    print(f"wrote {sys.argv[2]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
