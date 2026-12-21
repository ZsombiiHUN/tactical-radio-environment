"""Run with python test_ptt_beep.py <TRE_TEST_BUILD directory>."""
from array import array
from contextlib import ExitStack
import os
import queue
from pathlib import Path
import re
import sys
import tempfile
import base64
import io
import wave
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
from test_duplex import CALLBACK, Client


def main():
    source = Path(__file__).resolve().parents[2] / "addons/sys_sounds/sounds/beep.b64"
    chunks = re.findall(r'"([^"]*)"', source.read_text())
    with tempfile.TemporaryDirectory() as tmp, ExitStack() as stack:
        root = Path(tmp)
        stack.enter_context(patch.dict(os.environ, TMP=tmp, TEMP=tmp))
        client = Client(Path(sys.argv[1]).resolve(), root, 1, stack)
        cache = root / "tre" / "Acre_GenericBeep"

        replies = queue.Queue()

        @CALLBACK
        def callback(name, function, data):
            if function == b"msg" and data.startswith((b"handleLoadedSound:", b"handleGetClientID:", b"handleSoundError:")):
                replies.put(data.rstrip(b","))
            return 50

        client.dll.RVExtensionRegisterCallback(callback)
        client.send("getClientID:2:3,123,")
        bank = re.compile(rb",2:3,bank-\d+\.\d+\.\d+\.\d+$")
        assert bank.search(replies.get(timeout=3))

        def load(sound, parts=chunks):
            for n, data in enumerate(parts, 1):
                client.send(f"loadSound:{sound},{n},{len(parts)},{data},")
            assert replies.get(timeout=3) == f"handleLoadedSound:{sound},1".encode()

        def play(label, sound="Acre_GenericBeep", frames=5510):
            client.send("ping:", f"playLoadedSound:{sound},0,0,0,0,1,0,1,0,")
            # Wait for the plugin to process the play request before mixing audio.
            client.send("getClientID:2:3,123,")
            assert bank.search(replies.get(timeout=3)), label
            audio = array("h")
            # Each drain mixes 250 ms. Include the tail before playing the next clip.
            for _ in range(frames // 12000 + 1):
                client.run("drain", client)
                audio.frombytes((client.work / "speaker.raw").read_bytes())
            peak = max(map(abs, audio))
            print(label, "peak", peak, flush=True)
            return audio

        cold = play("before upload")
        load("Acre_GenericBeep")
        baseline = play("legacy upload")
        assert not cache.exists()
        missing = play("after cleanup")
        cache.mkdir(parents=True)
        load("Acre_GenericBeep")
        blocked = play("write blocked")
        assert any(baseline) and cold == baseline == missing == blocked

        load("CustomBeep")
        assert play("custom sound", "CustomBeep") == baseline
        client.send("loadSound:CustomBeep,1,3,AAAA,", "loadSound:CustomBeep,3,3,,")
        assert replies.get(timeout=3) == b"handleLoadedSound:CustomBeep,0"
        assert play("interrupted replacement", "CustomBeep") == baseline

        for bad in ("!!!!", "A===", "AAAA"):
            client.send(f"loadSound:CustomBeep,1,2,{bad},", "loadSound:CustomBeep,2,2,,")
            assert replies.get(timeout=3) == b"handleLoadedSound:CustomBeep,0"
        client.send("loadSound:CustomBeep,1,4097,AAAA,", "loadSound:CustomBeep,4097,4097,,")
        assert replies.get(timeout=3) == b"handleLoadedSound:CustomBeep,0"
        assert play("invalid replacement", "CustomBeep") == baseline

        # Third-party sounds: any sample rate and unpadded Base64 load like they did with the old loader,
        # WAVE_FORMAT_EXTENSIBLE is read through its sub-format, stereo is still refused.
        def encoded(rate, channels=1, extensible=False, pad=True):
            out = io.BytesIO()
            with wave.open(out, "wb") as wav:
                wav.setparams((channels, 2, rate, 0, "NONE", ""))
                wav.writeframes(array("h", [9000, -9000] * 2000 * channels).tobytes())
            data = out.getvalue()
            if extensible:
                fmt = (b"fmt " + (40).to_bytes(4, "little") + (0xFFFE).to_bytes(2, "little")
                       + data[22:36] + (22).to_bytes(2, "little") + (16).to_bytes(2, "little")
                       + (4).to_bytes(4, "little") + b"\x01\x00\x00\x00\x00\x00\x10\x00\x80\x00\x00\xaa\x00\x38\x9b\x71")
                data = b"RIFF" + (4 + len(fmt) + len(data) - 36).to_bytes(4, "little") + b"WAVE" + fmt + data[36:]
            text = base64.b64encode(data).decode()
            if not pad:
                text = text.rstrip("=")
                assert len(text) % 4, "the sample must need padding"
            return [text[i:i + 1000] for i in range(0, len(text), 1000)] + [""]

        for label, parts in [("44.1 kHz", encoded(44100)), ("extensible", encoded(48000, extensible=True)),
                             ("unpadded", encoded(48000, pad=False))]:
            load("ThirdParty", parts)
            assert any(play(label + " third-party sound", "ThirdParty", 4000)), label
        for n, data in enumerate(stereo := encoded(48000, 2), 1):
            client.send(f"loadSound:Stereo,{n},{len(stereo)},{data},")
        assert replies.get(timeout=3) == b"handleLoadedSound:Stereo,0"

        stack.close()
        with ExitStack() as second, patch.dict(os.environ, TMP=tmp, TEMP=tmp):
            client = Client(Path(sys.argv[1]).resolve(), root / "restart", 1, second)
            client.dll.RVExtensionRegisterCallback(callback)
            assert play("restarted plugin before upload") == baseline

            config = (source.parents[1] / "CfgAcreSounds.hpp").read_text()
            entries = re.findall(r"class\s+(\w+)\s*\{\s*sound\s*=\s*([^;]+);", config)
            assert entries and len(entries) == config.count("sound =")
            for name, path in entries:
                relative = path.replace("\\", "/").split("sounds/")[-1].rstrip('")')
                parts = re.findall(r'"([^"]*)"', (source.parent / relative).read_text())
                with wave.open(io.BytesIO(base64.b64decode("".join(parts)))) as wav:
                    frames = wav.getnframes()
                builtin = play(name, name, frames)
                assert any(builtin), name
                load("UploadedClip", parts)
                assert play("uploaded " + name, "UploadedClip", frames) == builtin, name


if __name__ == "__main__":
    main()
