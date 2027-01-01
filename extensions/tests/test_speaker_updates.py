"""Run with python test_speaker_updates.py <TRE test build> on Windows."""
import ctypes as ct
import math
import queue
import sys
import tempfile
import time
from array import array
from contextlib import ExitStack
from pathlib import Path

from test_duplex import CALLBACK, Client


def check(client):
    tone = array("h", (round(3200 * math.sin(math.tau * 400 * i / 48000)) for i in range(19200)))
    (client.work / "wire.raw").write_bytes(tone.tobytes())

    replies = queue.Queue()

    def on_message(name, function, data):
        message = (function or b"").decode() + " " + (data or b"").decode()
        if "handleGetPluginVersion:" in message:
            replies.put(message)
        return 50

    client.callback = CALLBACK(on_message)
    client.dll.RVExtensionRegisterCallback(client.callback)

    def settle(*messages):
        # The plugin works through its messages in order: its reply to the last one means the others are in place,
        # also on a busy machine where a fixed wait is too short.
        client.send(*messages, "getPluginVersion:")
        try:
            replies.get(timeout=10)
        except queue.Empty:
            raise TimeoutError(("no answer from the plugin", messages)) from None

    def level(update):
        settle("updateSpeakingData:" + update)
        client.run("receive", client)
        samples = array("h")
        samples.frombytes((client.work / "speaker.raw").read_bytes())
        tail = samples[-19200:]
        return math.sqrt(sum(x * x for x in tail) / len(tail))

    settle()  # The plugin ignores talkers until the game is connected in both directions
    client.run("command ext_remoteStartSpeaking:2,0,2:2,0,,1,0,", client)
    direct = "d,2,0,1,0,1,0,0,1,0,1,"
    assert level(direct) > 100
    assert level("m,2,0,") < 10
    assert level(direct) > 100

    client.run("command ext_remoteStartSpeaking:2,0,2:2,1,ACRE_PRC343_ID_1,1,0,", client)
    silent = "0,1,1,0,0,0,0,1,"
    audible = "1,1,1,0,0,0,0,1,"
    assert level("r,2,0,2," + silent + audible) > 100
    assert level("r,2,0,1," + silent) < 10
    assert level("r,2,0,1," + audible) > 100
    assert level("r,2,0,0,") < 10


def check_game_reconnect(client):
    # A peer's stop that arrives while the game is away must not leave its transmission behind.
    received = queue.Queue()

    def on_message(name, function, data):
        received.put((function or b"").decode() + " " + (data or b"").decode())
        return 50

    client.callback = CALLBACK(on_message)
    client.dll.RVExtensionRegisterCallback(client.callback)

    def host(cmd):
        # Not client.run: its keep-alive pings fail while the game is disconnected.
        client.proc.stdin.write(cmd + "\n")
        client.proc.stdin.flush()
        deadline = time.monotonic() + 12
        while time.monotonic() < deadline:
            line = client.lines.get(timeout=12)
            if line == "done " + cmd:
                return
            if line.startswith(("error ", "unknown ", "host exited")):
                raise RuntimeError((cmd, line))
        raise TimeoutError(cmd)

    def game_saw_start():
        deadline = time.monotonic() + 3
        while time.monotonic() < deadline:
            try:
                if "remoteStartSpeaking:2," in received.get(timeout=.2):
                    return True
            except queue.Empty:
                client.call("send", '"ping:"')
        return False

    start = "command ext_remoteStartSpeaking:2,0,2:2,1,ACRE_PRC343_ID_2,1,0,"
    host(start)
    assert game_saw_start(), "remote start reaches the game"

    client.call("close")
    time.sleep(.3)
    host("command ext_remoteStopSpeaking:2,2:2,")
    for _ in range(150):
        if client.call("connect") == 0:
            break
        time.sleep(.1)
    else:
        raise RuntimeError("game did not reconnect")
    time.sleep(.3)
    while not received.empty():
        received.get()

    host(start)
    assert game_saw_start(), "the same transmission after a game reconnect reaches the game"


def check_left_talkers(client):
    # A talker who is gone cannot send a stop: the plugin has to end the transmission in the game.
    received = queue.Queue()

    def on_message(name, function, data):
        received.put((function or b"").decode() + " " + (data or b"").decode())
        return 50

    client.callback = CALLBACK(on_message)
    client.dll.RVExtensionRegisterCallback(client.callback)

    def game_saw(text, seconds):
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            try:
                if text in received.get(timeout=.2):
                    return True
            except queue.Empty:
                client.send("ping:")
        return False

    # 1 is our own client: leaving the channel also leaves the talkers in it behind
    for event in ("leave 2", "timeout 2", "kick 2", "ban 2", "move 2 8", "move 1 8"):
        client.run("command ext_remoteStartSpeaking:2,0,2:2,1,ACRE_PRC343_ID_3,1,0,", client)
        assert game_saw("remoteStartSpeaking:2,", 3), f"start before '{event}' reaches the game"
        client.run(event, client)
        assert game_saw("remoteStopSpeaking:2,2:2,", 3), f"'{event}' ends the transmission"
    # Another client leaving, or the talker staying in our channel, changes nothing
    client.run("command ext_remoteStartSpeaking:2,0,2:2,1,ACRE_PRC343_ID_3,1,0,", client)
    assert game_saw("remoteStartSpeaking:2,", 3)
    for event in ("leave 5", "move 2 7"):
        client.run(event, client)
        assert not game_saw("remoteStopSpeaking:", 1), f"'{event}' keeps the transmission"


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as root, ExitStack() as stack:
        client = Client(Path(sys.argv[1]).resolve(), Path(root), 1, stack)
        check(client)
        check_game_reconnect(client)
        check_left_talkers(client)
