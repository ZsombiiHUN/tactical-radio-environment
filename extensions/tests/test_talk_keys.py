"""Run with python test_talk_keys.py <TRE test build> on Windows.

Several talk keys at once, releases of keys that are not held, a muted microphone, and a change of the speaker layout.
"""
import math
import queue
import sys
import tempfile
import time
from array import array
from contextlib import ExitStack
from pathlib import Path

from test_duplex import Client
from test_session import wait_connected

RADIO = "ACRE_PRC343_ID_1"
RADIO_DOWN = f"startRadioSpeaking:{RADIO},"
RADIO_UP = "stopRadioSpeaking:"
KEYS = {"intercom": ("startIntercomSpeaking:", "stopIntercomSpeaking:"),
        "god": ("startGodModeSpeaking:", "stopGodModeSpeaking:"),
        "zeus": ("startZeusSpeaking:", "stopZeusSpeaking:")}
TYPES = {"0": "direct", "1": "radio", "3": "intercom", "5": "god", "6": "zeus"}


class Talker:
    """What the other players and the microphone get to see: "start radio", "stop", "open", "close"."""

    def __init__(self, client):
        self.client = client

    def seen(self):
        time.sleep(.35)
        out = []
        for source in (self.client.lines, self.client.commands):
            while True:
                try:
                    line = source.get_nowait()
                except queue.Empty:
                    break
                if line.startswith("ext_remoteStartSpeaking"):
                    fields = line.split(",")
                    out.append("start " + TYPES[fields[3]])
                    assert (fields[4] == RADIO) == (fields[3] == "1"), line
                elif line.startswith("ext_remoteStopSpeaking"):
                    out.append("stop")
                elif line.startswith("ptt "):
                    out.append(line.split()[2])
        return out

    def key(self, message):
        self.client.send("getClientID:1:1,", message)
        return self.seen()

    def host(self, command):
        self.client.proc.stdin.write(command + "\n")
        self.client.proc.stdin.flush()
        return self.seen()


def same(label, got, want):
    assert got == want, f"{label}: got {got}, expected {want}"


def check_second_key(t, name, teamspeak_reports):
    down, up = KEYS[name]

    def talk(status):
        if teamspeak_reports:
            t.host(f"talk {status}")

    # The second key is released first: back to the radio, with the microphone open all the time
    same("radio down", t.key(RADIO_DOWN), ["open", "start radio"])
    talk(1)
    assert t.key(down)[-1] == f"start {name}"
    same(f"{name} up, radio held", t.key(up), ["stop", "start radio"])
    same("radio up", t.key(RADIO_UP), ["close", "stop"])
    talk(0)

    # The first key is released first: nothing changes for the others
    t.key(RADIO_DOWN)
    talk(1)
    t.key(down)
    same(f"radio up, {name} pressed last", t.key(RADIO_UP), [])
    same(f"{name} up", t.key(up), ["close", "stop"])
    talk(0)

    # The other way round
    t.key(down)
    talk(1)
    assert t.key(RADIO_DOWN)[-1] == "start radio"
    same(f"radio up, {name} held", t.key(RADIO_UP), ["stop", f"start {name}"])
    same(f"{name} up", t.key(up), ["close", "stop"])
    talk(0)

    # Nothing is left behind: the next press opens the microphone again
    same("radio down afterwards", t.key(RADIO_DOWN), ["open", "start radio"])
    talk(1)
    same("radio up afterwards", t.key(RADIO_UP), ["close", "stop"])
    talk(0)


def check_unheld_release(t):
    releases = [up for _, up in KEYS.values()] + [RADIO_UP]
    for up in releases:
        same(f"{up} while silent", t.key(up), [])
    t.key(RADIO_DOWN)
    for up in releases[:-1]:
        same(f"{up} on the radio", t.key(up), [])
    t.key(RADIO_UP)
    same("direct speech", t.host("talk 1"), ["start direct"])
    for up in releases:
        same(f"{up} during direct speech", t.key(up), [])
    same("direct speech ends", t.host("talk 0"), ["stop"])


def check_radio_over_direct(t):
    # TeamSpeak's own push-to-talk is held before, during and after the radio key
    t.host("talk 1")
    same("radio over direct speech", t.key(RADIO_DOWN), ["stop", "start radio"])
    same("back to direct speech", t.key(RADIO_UP), ["stop", "start direct"])
    same("direct speech ends", t.host("talk 0"), ["stop"])


def check_muted_microphone(t):
    # TeamSpeak reports no talking for the radio key
    t.key(RADIO_DOWN)
    t.key(RADIO_UP)
    same("first direct speech afterwards", t.host("talk 1"), ["start direct"])
    same("its end", t.host("talk 0"), ["stop"])


def check_voice_activation(t):
    t.host("vad 1")
    down, up = KEYS["intercom"]
    same("radio down", t.key(RADIO_DOWN), ["start radio"])
    t.host("talk 1")
    assert t.key(down)[-1] == "start intercom"
    same("intercom up, radio held", t.key(up), ["stop", "start radio"])
    same("radio up while talking", t.key(RADIO_UP), ["stop", "start direct"])
    same("talking ends", t.host("talk 0"), ["stop"])
    t.host("vad 0")


def check_layouts(client):
    tone = array("h", (round(3200 * math.sin(math.tau * 400 * i / 48000)) for i in range(19200)))
    (client.work / "wire.raw").write_bytes(tone.tobytes())

    def levels(channels):
        client.run(f"layout {channels}", client)
        client.run("command ext_remoteStartSpeaking:2,0,2:2,0,,1,0,", client)
        time.sleep(.1)
        out = []
        for x, y in ((0, 10), (0, -10), (-10, 0), (10, 0)):
            client.send("ping:", "updateSelf:0,0,0,0,1,0,0,0,0,", f"updateSpeakingData:d,2,0,1,{x},{y},0,0,1,0,1,")
            time.sleep(.15)
            client.run("receive", client)
            samples = array("h")
            samples.frombytes((client.work / "speaker.raw").read_bytes())
            samples = samples[len(samples) // 2:]
            out.append([math.sqrt(sum(v * v for v in samples[i::channels]) / len(samples[i::channels])) for i in range(channels)])
        return out

    levels(2) # the first voice: the 3D headphone audio still settles
    before = levels(2)
    assert all(min(sides) > 20 for sides in before), before
    for surround in (8, 6):
        behind = levels(surround)[1]
        assert max(behind[4:]) > max(behind[:2]), f"{surround} channels, talker behind: {behind}"
        after = levels(2)
        for was, now in zip(before, after):
            for a, b in zip(was, now):
                assert abs(a - b) < .15 * a, f"stereo before and after {surround} channels: {before} {after}"


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as root, ExitStack() as stack:
        client = Client(Path(sys.argv[1]).resolve(), Path(root), 1, stack)
        wait_connected(client)
        talker = Talker(client)
        talker.seen()
        for key_name in KEYS:
            check_second_key(talker, key_name, True)
            check_second_key(talker, key_name, False)
        check_unheld_release(talker)
        check_radio_over_direct(talker)
        check_muted_microphone(talker)
        check_voice_activation(talker)
        check_layouts(client)
    print("talk keys and speaker layouts: ok")
