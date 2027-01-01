"""A talker whose start of speaking got lost is heard anyway (TalkerState.h).
Run with python test_lost_start.py <TRE test build> on Windows."""
import queue
import sys
import tempfile
import time
from contextlib import ExitStack
from pathlib import Path

from test_duplex import CALLBACK, Client

REPEAT = 2.0  # kRepeatMs
EXPIRE = 8.0  # kExpireMs

failures = []


def check(name, ok, detail=""):
    print(f"{'PASS' if ok else 'FAIL'} {name}{'' if ok or not detail else '  ' + str(detail)}")
    if not ok:
        failures.append(name)


class Player:
    """The plugin with its game. The other player is the "command" of ts_host."""

    def __init__(self, client):
        self.client = client
        self.game = queue.Queue()

        def on_message(name, function, data):
            text = (data or b"").decode()
            if text.startswith("remoteSt"):
                self.game.put(text)
            return 50

        client.callback = CALLBACK(on_message)
        client.dll.RVExtensionRegisterCallback(client.callback)

    def wait(self, source, text, seconds):
        # Pings meanwhile: the plugin drops a game that says nothing for 5 s
        end = time.monotonic() + seconds
        while time.monotonic() < end:
            try:
                message = source.get(timeout=.1)
            except queue.Empty:
                self.client.call("send", "ping:")
                continue
            if message.startswith(text):
                return message
        return ""

    def peer(self, message):
        # Not client.run: it needs a connected game
        self.client.proc.stdin.write(f"command {message}\n")
        self.client.proc.stdin.flush()
        while True:
            line = self.client.lines.get(timeout=5)
            if line == f"done command {message}":
                return

    def start(self, number, session=81):
        self.peer(f"ext_remoteStartSpeaking:2,0,2:2,1,ACRE_PRC343_ID_1,1.0,0,{session},{number},")

    def stop(self, number, session=81):
        self.peer(f"ext_remoteStopSpeaking:2,2:2,{session},{number},")


def check_talking(player):
    client, sent = player.client, player.client.commands
    client.send("getClientID:1:1,", "startRadioSpeaking:ACRE_PRC343_ID_5,")
    first = player.wait(sent, "ext_remoteStartSpeaking:1,", 3)
    began = time.monotonic()
    repeat = player.wait(sent, "ext_remoteStartSpeaking:1,", REPEAT + 1)
    check("the start is repeated while speaking", repeat != "" and repeat == first, (first, repeat))
    check("the repeat waits for the interval", time.monotonic() - began > REPEAT - .5)

    client.send("getClientID:1:9,")
    moved = player.wait(sent, "ext_remoteStartSpeaking:1,", REPEAT / 2)
    check("a new unit is announced at once", moved.split(",")[2:3] == ["1:9"], moved)
    client.send("stopRadioSpeaking:,")
    stop = player.wait(sent, "ext_remoteStopSpeaking:1,", 3)
    numbers = [m.rstrip(",").split(",")[-1] for m in (first, moved, stop)]
    check("every change has a higher number", numbers == ["1", "2", "3"], numbers)
    check("the stop is repeated once", player.wait(sent, "ext_remote", REPEAT + 1) == stop
          and player.wait(sent, "ext_remote", REPEAT + 1) == "")


def check_listening(player):
    client, game = player.client, player.game
    # The start arrives while the listener's game is not connected
    client.call("close")
    time.sleep(.4)
    player.start(1)
    end = time.monotonic() + 15
    while client.call("connect") != 0 and time.monotonic() < end:
        time.sleep(.1)
    check("the missed start is really missed", player.wait(game, "remoteStartSpeaking:2,", 1) == "")
    player.start(1)
    check("the repeat starts the talker", player.wait(game, "remoteStartSpeaking:2,", 2) != "")
    player.start(1)
    check("another repeat changes nothing", player.wait(game, "remoteSt", 1) == "")

    player.stop(2)
    check("the stop ends the talker", player.wait(game, "remoteStopSpeaking:2,", 2) != "")
    player.start(1)
    check("a start older than the stop is ignored", player.wait(game, "remoteSt", 1) == "")

    player.start(3)
    began = time.monotonic()
    check("the next transmission starts", player.wait(game, "remoteStartSpeaking:2,", 2) != "")
    check("a talker without repeats ends", player.wait(game, "remoteStopSpeaking:2,", EXPIRE + 2) != "")
    check("but not before their time is up", time.monotonic() - began > EXPIRE - .5)
    player.start(3)
    check("and comes back with the next repeat", player.wait(game, "remoteStartSpeaking:2,", 2) != "")
    player.start(1, session=82)
    player.stop(2, session=82)
    check("a restarted plugin counts from the beginning", player.wait(game, "remoteStopSpeaking:2,", 2) != "")

    # An older plugin: no numbers, no repeats
    player.peer("ext_remoteStartSpeaking:2,0,2:2,1,ACRE_PRC343_ID_1,1.0,0,")
    check("a talker with an older plugin starts", player.wait(game, "remoteStartSpeaking:2,", 2) != "")
    check("and does not expire", player.wait(game, "remoteSt", EXPIRE + 1.5) == "")
    player.peer("ext_remoteStopSpeaking:2,2:2,")
    check("and stops", player.wait(game, "remoteStopSpeaking:2,", 2) != "")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as root, ExitStack() as stack:
        tested = Player(Client(Path(sys.argv[1]).resolve(), Path(root), 1, stack))
        time.sleep(.5)
        check_talking(tested)
        check_listening(tested)
    print(f"\n{len(failures)} failed" if failures else "\nall checks passed")
    sys.exit(1 if failures else 0)
