"""Run with python test_session.py <TRE test build> on Windows."""
import queue
import sys
import tempfile
import threading
import time
from contextlib import ExitStack
from pathlib import Path

from test_duplex import CALLBACK, Client


def wait_connected(client):
    # The game side connects before the plugin has noticed it on both pipes. Until then TRE still follows the selected
    # tab, which would drop this connection. A pong needs both pipes.
    ponged = threading.Event()

    def on_message(name, function, data):
        if (data or b"").startswith(b"pong:"):
            ponged.set()
        return 50

    client.callback = CALLBACK(on_message)
    client.dll.RVExtensionRegisterCallback(client.callback)
    deadline = time.monotonic() + 6
    while not ponged.is_set():
        assert time.monotonic() < deadline, "the plugin did not answer the game"
        client.send("ping:")
        ponged.wait(.1)


def check(client):
    def expect(message):
        while True:
            line = client.lines.get(timeout=4)
            if line.startswith(("input ", "ptt ", "mute ", "unmute ", "relay ext_handleGetClientID:")):
                assert line == message, (line, message)
                return

    wait_connected(client)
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
    check_lost_server(client, expect)


def check_lost_server(client, expect):
    # Muted by the game (unconscious) when TeamSpeak loses the server: the mute must not outlive the reconnect.
    for _ in range(150):
        if client.call("connect") == 0:
            break
        time.sleep(.1)
    else:
        raise RuntimeError("game did not reconnect")
    # The read pipe opens first; repeat like the game does until the plugin takes the mute.
    deadline = time.monotonic() + 6
    line = ""
    while not line.startswith("input "):
        assert time.monotonic() < deadline, "the game's mute did not arrive"
        client.send("localMute:1,")
        try:
            line = client.lines.get(timeout=.3)
        except queue.Empty:
            pass
    assert line == "input 1 1", line

    def host(cmd):
        client.proc.stdin.write(cmd + "\n")
        client.proc.stdin.flush()

    host("lose-server")
    client.call("close")
    host("rejoin-server")
    expect("input 1 0")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as root, ExitStack() as stack:
        check(Client(Path(sys.argv[1]).resolve(), Path(root), 1, stack))
