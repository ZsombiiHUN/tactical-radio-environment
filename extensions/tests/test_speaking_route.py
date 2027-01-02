"""Run with python test_speaking_route.py <TRE test build> on Windows.

What player 1's plugin sends through TeamSpeak when they key a radio must start and stop the transmission in player 2's
game. Both players use the same test build and its pipe names, so they run one after the other.
"""
import queue
import sys
import tempfile
import time
from contextlib import ExitStack
from pathlib import Path

from test_duplex import CALLBACK, Client

RADIO = "ACRE_PRC343_ID_1"


def record_talker(build, root):
    """The plugin commands player 1's plugin sends for two transmissions: [(start, stop), (start, stop)]."""
    with ExitStack() as stack:
        client = Client(build, root, 1, stack)
        # The read pipe opens first; repeat like the game does until the plugin takes the messages.
        for _ in range(20):
            client.send("getClientID:1:1,", f"startRadioSpeaking:{RADIO},")
            try:
                start = client.commands.get(timeout=.3)
                break
            except queue.Empty:
                client.send("stopRadioSpeaking:")
        else:
            raise RuntimeError("player 1's plugin sent no start")
        client.send("stopRadioSpeaking:")
        stop = client.commands.get(timeout=3)
        # A start is only good for one transmission: the plugin ignores one that is older than the last stop
        client.send(f"startRadioSpeaking:{RADIO},", "stopRadioSpeaking:")
        transmissions = [(start, stop), (client.commands.get(timeout=3), client.commands.get(timeout=3))]
    for start, stop in transmissions:
        assert start.startswith("ext_remoteStartSpeaking:1,") and RADIO in start, start
        assert stop.startswith("ext_remoteStopSpeaking:1,"), stop
    return transmissions


def check_listener(build, root, transmissions):
    received = queue.Queue()

    def on_message(name, function, data):
        received.put((data or b"").decode())
        return 50

    with ExitStack() as stack:
        client = Client(build, root, 2, stack)
        client.callback = CALLBACK(on_message)
        client.dll.RVExtensionRegisterCallback(client.callback)

        def game_got(prefix, seconds):
            deadline = time.monotonic() + seconds
            while time.monotonic() < deadline:
                client.send("ping:")
                try:
                    while True:
                        if received.get(timeout=.1).startswith(prefix):
                            return True
                except queue.Empty:
                    pass
            return False

        assert game_got("pong:", 6), "player 2's plugin did not answer the game"

        client.run("command-from other_plugin " + transmissions[0][0], client)
        assert not game_got("remoteStartSpeaking:", 1), "a command from another plugin is ignored"

        # tre_win32: players who still have TRE 1.2.0 or older in a 32-bit TeamSpeak
        for plugin, (start, stop) in zip(("tre_win64", "tre_win32"), transmissions):
            client.run(f"command-from {plugin} {start}", client)
            assert game_got("remoteStartSpeaking:1,", 3), f"start from {plugin} reaches player 2's game"
            client.run(f"command-from {plugin} {stop}", client)
            assert game_got("remoteStopSpeaking:1,", 3), f"stop from {plugin} reaches player 2's game"


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as root:
        build = Path(sys.argv[1]).resolve()
        check_listener(build, Path(root), record_talker(build, Path(root)))
