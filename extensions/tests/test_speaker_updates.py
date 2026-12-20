"""Run with python test_speaker_updates.py <TRE test build> on Windows."""
import math
import sys
import tempfile
import time
from array import array
from contextlib import ExitStack
from pathlib import Path

from test_duplex import Client


def check(client):
    tone = array("h", (round(3200 * math.sin(math.tau * 400 * i / 48000)) for i in range(19200)))
    (client.work / "wire.raw").write_bytes(tone.tobytes())

    def level(update):
        client.send("updateSpeakingData:" + update)
        time.sleep(.15)
        client.run("receive", client)
        samples = array("h")
        samples.frombytes((client.work / "speaker.raw").read_bytes())
        tail = samples[-19200:]
        return math.sqrt(sum(x * x for x in tail) / len(tail))

    client.run("command ext_remoteStartSpeaking:2,0,2:2,0,,1,0,", client)
    time.sleep(.1)
    direct = "d,2,0,1,0,1,0,0,1,0,1,"
    assert level(direct) > 100
    assert level("m,2,0,") < 10
    assert level(direct) > 100

    client.run("command ext_remoteStartSpeaking:2,0,2:2,1,ACRE_PRC343_ID_1,1,0,", client)
    time.sleep(.1)
    silent = "0,1,1,0,0,0,0,1,"
    audible = "1,1,1,0,0,0,0,1,"
    assert level("r,2,0,2," + silent + audible) > 100
    assert level("r,2,0,1," + silent) < 10
    assert level("r,2,0,1," + audible) > 100
    assert level("r,2,0,0,") < 10


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as root, ExitStack() as stack:
        check(Client(Path(sys.argv[1]).resolve(), Path(root), 1, stack))
