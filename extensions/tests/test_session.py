"""Run with python test_session.py <TRE test build> on Windows."""
import sys
import tempfile
from contextlib import ExitStack
from pathlib import Path

from test_duplex import Client


def check(client):
    def expect(message):
        while True:
            line = client.lines.get(timeout=4)
            if line.startswith(("input ", "ptt ", "mute ", "unmute ", "relay ext_handleGetClientID:")):
                assert line == message, (line, message)
                return

    client.run("second-tab", client)
    client.run("manual-mute", client)
    client.send("localMute:0,", "localMute:1,", "localMute:0,", "getClientID:1:1,")
    expect("relay ext_handleGetClientID:1,1:1,")
    client.run("manual-unmute", client)
    client.send("localMute:1,", "localMute:0,", "setMuted:3,1,3,0,2,1,", "startRadioSpeaking:ACRE_PRC343_ID_1,")
    expect("input 1 1")
    expect("input 1 0")
    expect("mute 1 2")
    expect("ptt 1 open")
    client.call("close")
    expect("ptt 1 close")
    expect("unmute 1 2")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as root, ExitStack() as stack:
        check(Client(Path(sys.argv[1]).resolve(), Path(root), 1, stack))
