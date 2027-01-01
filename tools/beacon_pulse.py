"""Generate matching receiver and TeamSpeak distress pulses at 48 kHz."""
import ctypes as ct
import math
from pathlib import Path
import sys

from squelch_tail import RATE, acre_b64, wav_bytes


class Info(ct.Structure):
    _fields_ = [("frames", ct.c_int64), ("samplerate", ct.c_int), ("channels", ct.c_int),
                ("format", ct.c_int), ("sections", ct.c_int), ("seekable", ct.c_int)]


def main():
    directory = Path(__file__).resolve().parents[1] / "addons" / "sys_beacon"
    # A single, tapered 610 to 450 Hz monitor tone. No transient or second chirp.
    samples = []
    duration = 0.14
    for i in range(round(duration * RATE)):
        t = i / RATE
        envelope = math.sin(math.pi * t / duration) ** 2
        phase = math.tau * (610 * t - 80 * t * t / duration)
        samples.append(0.20 * envelope * math.sin(phase))

    lib = ct.CDLL(sys.argv[1] if len(sys.argv) > 1 else "libsndfile.so.1")
    lib.sf_open.restype = ct.c_void_p
    info = Info(0, RATE, 1, 0x200060, 0, 0)  # Ogg Vorbis
    handle = ct.c_void_p(lib.sf_open(bytes(directory / "pulse.ogg"), 0x20, ct.byref(info)))
    if not handle:
        raise OSError("Cannot create pulse.ogg")
    pcm = (ct.c_float * len(samples))(*samples)
    count = lib.sf_writef_float(handle, pcm, ct.c_int64(len(samples)))
    if lib.sf_close(handle) or count != len(samples):
        raise OSError("Incomplete pulse.ogg")
    (directory / "pulse.b64").write_text(acre_b64(wav_bytes(samples)), encoding="ascii", newline="\n")


if __name__ == "__main__":
    main()
