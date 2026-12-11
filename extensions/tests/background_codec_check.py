#!/usr/bin/env python3
"""Radio background through the real Opus codec, at TeamSpeak's bit rates (manual check, not part of run_tests.py).

Runs the plugin's own encoder and decoder (tre_audio_lab bgencode/bgdecode) around a libopus encode/decode and
reports, per codec setting:
  echo      game sound left in the voice that players next to the talker hear (dB, relative to the game sound)
  game r    how well radios get the game sound back (correlation of the band energies over time, 1 = perfect)
  voice     voice after the codec with game sound, against the voice alone through the same codec (SNR, dB)

usage: python -I background_codec_check.py <tre_audio_lab.exe> <opus.dll> <voice.wav 48 kHz 16-bit mono> <work dir>
Needs numpy and scipy; opus.dll for example from the PyOgg wheel.
"""
import ctypes
import os
import subprocess
import sys

import numpy as np
from scipy import signal
from scipy.io import wavfile

RATE = 48000
FRAME = 960
VOIP, AUDIO = 2048, 2049
# TeamSpeak's estimated bit rates (client SDK): Opus Voice quality 4/5/6/8/10, Opus Music 3/6
SETTINGS = [("Opus Voice q4", VOIP, 20480), ("Opus Voice q5", VOIP, 24576), ("Opus Voice q6", VOIP, 28672),
            ("Opus Voice q8", VOIP, 36864), ("Opus Voice q10", VOIP, 45056),
            ("Opus Music q3", AUDIO, 28800), ("Opus Music q6", AUDIO, 50400)]


def opus_round_trip(opus, x, application, bitrate):
    error = ctypes.c_int()
    encoder = opus.opus_encoder_create(RATE, 1, application, ctypes.byref(error))
    decoder = opus.opus_decoder_create(RATE, 1, ctypes.byref(error))
    opus.opus_encoder_ctl(encoder, 4002, ctypes.c_int32(bitrate))
    pcm = np.clip(np.round(x * 32767), -32768, 32767).astype(np.int16)
    n = len(pcm) // FRAME * FRAME
    out = np.zeros(n, dtype=np.int16)
    packet = ctypes.create_string_buffer(4000)
    for i in range(0, n, FRAME):
        frame = np.ascontiguousarray(pcm[i:i + FRAME])
        size = opus.opus_encode(encoder, frame.ctypes.data_as(ctypes.POINTER(ctypes.c_int16)), FRAME, packet, 4000)
        target = out[i:i + FRAME]
        opus.opus_decode(decoder, packet.raw[:size], size, target.ctypes.data_as(ctypes.POINTER(ctypes.c_int16)), FRAME, 0)
    opus.opus_encoder_destroy(encoder)
    opus.opus_decoder_destroy(decoder)
    return out.astype(np.float64) / 32767


def battle_sound(n, rng):
    """Rotor thump, engine hum, gunfire bursts and one explosion, roughly as loud as a game mix."""
    t = np.arange(n) / RATE
    rotor = signal.lfilter(*signal.butter(2, 400 / (RATE / 2)), rng.standard_normal(n))
    bed = 0.15 * rotor * (0.5 + 0.5 * np.sign(np.sin(2 * np.pi * 18 * t)))
    for k in range(1, 8):
        bed += 0.02 / k * np.sin(2 * np.pi * 62 * k * t + k)
    for start in rng.uniform(0.3, n / RATE - 0.5, 14):
        i = int(start * RATE)
        length = min(int(0.25 * RATE), n - i)
        burst = signal.lfilter(*signal.butter(2, [300 / (RATE / 2), 6000 / (RATE / 2)], "band"), rng.standard_normal(length))
        bed[i:i + length] += 0.6 * np.exp(-np.arange(length) / (0.035 * RATE)) * burst
    i = n // 2
    length = min(int(1.6 * RATE), n - i)
    boom = signal.lfilter(*signal.butter(2, 900 / (RATE / 2)), rng.standard_normal(length))
    bed[i:i + length] += 0.8 * np.exp(-np.arange(length) / (0.4 * RATE)) * boom
    return np.clip(bed, -1, 1)


def band_correlation(reference, test):
    n = min(len(reference), len(test))
    frequencies, _, a = signal.stft(reference[:n], RATE, nperseg=1024)
    _, _, b = signal.stft(test[:n], RATE, nperseg=1024)
    edges = np.geomspace(300, 3600, 13)
    la, lb = [], []
    for low, high in zip(edges[:-1], edges[1:]):
        band = (frequencies >= low) & (frequencies < high)
        la.append(np.log10((np.abs(a[band]) ** 2).sum(0) + 1e-9))
        lb.append(np.log10((np.abs(b[band]) ** 2).sum(0) + 1e-9))
    return float(np.corrcoef(np.concatenate(la), np.concatenate(lb))[0, 1])


def rms(x):
    return float(np.sqrt(np.mean(np.square(x)) + 1e-20))


def read(path):
    rate, data = wavfile.read(path)
    assert rate == RATE
    return data.astype(np.float64) / 32768


def write(path, x):
    wavfile.write(path, RATE, np.clip(np.round(x * 32767), -32768, 32767).astype(np.int16))


def main():
    if len(sys.argv) != 5:
        print(__doc__)
        return 1
    lab, dll, voice_path, work = sys.argv[1:]
    os.makedirs(work, exist_ok=True)
    opus = ctypes.CDLL(dll)
    opus.opus_encoder_create.restype = ctypes.c_void_p
    opus.opus_decoder_create.restype = ctypes.c_void_p
    opus.opus_encoder_ctl.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int32]
    opus.opus_encoder_destroy.argtypes = [ctypes.c_void_p]
    opus.opus_decoder_destroy.argtypes = [ctypes.c_void_p]
    opus.opus_encode.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_int16), ctypes.c_int, ctypes.c_char_p, ctypes.c_int32]
    opus.opus_decode.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_int32, ctypes.POINTER(ctypes.c_int16), ctypes.c_int, ctypes.c_int]

    voice = read(voice_path)
    voice = voice / np.max(np.abs(voice)) * 0.5
    game = battle_sound(len(voice), np.random.default_rng(7))
    silence = np.zeros_like(voice)
    files = {name: os.path.join(work, name + ".wav") for name in ("voice", "game", "silence")}
    write(files["voice"], voice)
    write(files["game"], game)
    write(files["silence"], silence)

    def encode(voice_file, game_file, name):
        path = os.path.join(work, name + ".wav")
        subprocess.run([lab, "bgencode", voice_file, game_file, path], check=True)
        return read(path)

    def decode(stream, name):
        stream_path = os.path.join(work, name + "_rx.wav")
        write(stream_path, stream)
        voice_out = os.path.join(work, name + "_voice.wav")
        game_out = os.path.join(work, name + "_game.wav")
        subprocess.run([lab, "bgdecode", stream_path, voice_out, game_out], check=True)
        return read(voice_out), read(game_out)

    both = encode(files["voice"], files["game"], "tx_both")
    game_only = encode(files["silence"], files["game"], "tx_game")
    voice_only = encode(files["voice"], files["silence"], "tx_voice")
    _, game_reference = decode(game_only, "nocodec")  # what radios get without any codec
    settle = RATE // 10

    print(f"{'setting':<16}{'echo dB':>9}{'game r':>8}{'voice dB':>10}")
    for label, application, bitrate in SETTINGS:
        tag = label.replace(" ", "_")
        echo_voice, _ = decode(opus_round_trip(opus, game_only, application, bitrate), tag + "_g")
        echo = 20 * np.log10(rms(echo_voice[settle:]) / rms(game[settle:]))
        voice_with, game_out = decode(opus_round_trip(opus, both, application, bitrate), tag + "_b")
        voice_alone, _ = decode(opus_round_trip(opus, voice_only, application, bitrate), tag + "_v")
        n = min(len(voice_with), len(voice_alone))
        snr = 10 * np.log10(np.sum(voice_alone[settle:n] ** 2) / (np.sum((voice_alone[settle:n] - voice_with[settle:n]) ** 2) + 1e-20))
        r = band_correlation(game_reference[settle:], game_out[settle:])
        print(f"{label:<16}{echo:9.1f}{r:8.3f}{snr:10.1f}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
