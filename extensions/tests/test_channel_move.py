"""Run with python test_channel_move.py <TRE test build> on Windows.

The channel name and password from the mission settings must reach TeamSpeak unchanged, whatever letters they contain.
The channels are in ts_host.cpp.
"""
import queue
import sys
import tempfile
import time
from contextlib import ExitStack
from pathlib import Path

from test_duplex import Client
from test_session import wait_connected


def code_points(text):
    return " ".join(str(ord(c)) for c in text)


def utf16_units(text):
    data = text.encode("utf-16-le")
    return " ".join(str(int.from_bytes(data[i:i + 2], "little")) for i in range(0, len(data), 2))


def next_move(client, seconds):
    """The (channel, password) TeamSpeak is asked to move to, or None."""
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        client.send("ping:")
        try:
            line = client.lines.get(timeout=.2)
        except queue.Empty:
            continue
        if line.startswith("join "):
            _, tab, channel, password = line.split(" ")
            assert tab == "1", line
            return int(channel), bytes.fromhex(password[1:]).decode()
    return None


def check(client):
    wait_connected(client)

    def move(name, password, server="Server", encode=code_points):
        client.send("setTs3ChannelDetails:" + ",".join(encode(x) for x in (name, password, server)) + ",")
        return next_move(client, 4)

    for name, password, channel in (
        ("Ops", "secret", 20),
        ("Hadművelet", "jelszó", 21),
        ("Операция", "пароль", 22),
        ("Alpha, Bravo", "a,b", 23),
        ("Radio \U0001F4FB", "\U0001F511", 24),
    ):
        for encode in (code_points, utf16_units):
            result = move(name, password, encode=encode)
            assert result == (channel, password), (ascii(name), encode.__name__, ascii(result))
    # Without a channel name the server name picks the channel with "ACRE" in its name
    result = move("", "", "Night Ops, EU")
    assert result == (25, "acre"), ascii(result)

    # Codes that are not text: nothing moves, and the next valid message still works
    client.send("setTs3ChannelDetails:79 x 115,,83,")
    result = next_move(client, 1)
    assert result is None, ascii(result)
    assert move("Ops", "secret") == (20, "secret")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as root, ExitStack() as stack:
        check(Client(Path(sys.argv[1]).resolve(), Path(root), 1, stack))
