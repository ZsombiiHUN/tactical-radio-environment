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
        assert replies.get(timeout=3).endswith(b",2:3,bank1")

        def load(sound, parts=chunks):
            for n, data in enumerate(parts, 1):
                client.send(f"loadSound:{sound},{n},{len(parts)},{data},")
            assert replies.get(timeout=3) == f"handleLoadedSound:{sound},1".encode()

        def play(label, sound="Acre_GenericBeep", frames=5510):
            client.send("ping:", f"playLoadedSound:{sound},0,0,0,0,1,0,1,0,")
            # Wait for the plugin to process the play request before mixing audio.
            client.send("getClientID:2:3,123,")
            assert replies.get(timeout=3).endswith(b",2:3,bank1"), label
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
