"""Mutes TRE sets for the game must always be lifted again, mutes the player set must stay.

Run with python test_mutes.py <TRE test build> [scenario or random seed ...] on Windows.
Checks whose voice TeamSpeak holds back in the end, not which requests were sent: after a refused unmute TeamSpeak shows
the talker as unmuted while the server goes on holding the voice back (see ts_host.cpp).
"""
import random
import sys
import tempfile
import time
from contextlib import ExitStack
from pathlib import Path

from test_duplex import CALLBACK, Client

FIRST = 20  # client IDs and people of these tests start here


class Bench:
    def __init__(self, client):
        self.client = client
        self.pongs = 0
        self.next_id = FIRST
        self.online = {}  # person -> client ID
        client.callback = CALLBACK(self.on_message)
        client.dll.RVExtensionRegisterCallback(client.callback)
        self.sync()

    def on_message(self, name, function, data):
        if (data or b"").startswith(b"pong:"):
            self.pongs += 1
        return 50

    def sync(self):
        """Returns when the plugin has worked off everything the game sent before."""
        for _ in range(3):  # the first pings of a new connection may be lost
            before = self.pongs
            self.client.send("ping:")
            deadline = time.monotonic() + 2
            while time.monotonic() < deadline:
                if self.pongs > before:
                    return
                time.sleep(.002)
        raise RuntimeError("the plugin did not answer the game")

    def host(self, command):
        """Without the keep-alive pings of Client.run: the game may be gone. Returns the line printed before 'done'."""
        self.client.proc.stdin.write(command + "\n")
        self.client.proc.stdin.flush()
        last = ""
        while True:
            line = self.client.lines.get(timeout=10)
            if line == "done " + command:
                return last
            assert not line.startswith(("unknown ", "host exited")), (command, line)
            if line.startswith("shown"):
                last = line

    def connect(self):
        deadline = time.monotonic() + 15
        while self.client.call("connect") != 0:
            assert time.monotonic() < deadline, "the game did not reconnect"
            time.sleep(.05)
        self.sync()

    def join(self, *people):
        for person in people:
            self.online[person] = self.next_id
            self.host(f"join {self.next_id} {person}")
            self.next_id += 1

    def leave(self, person):
        self.host(f"leave {self.online.pop(person)}")

    def rejoin(self, person):
        self.leave(person)
        self.join(person)

    def reconnect(self, game_first=False):
        if game_first:
            self.client.call("close")
        self.host("lose-server")
        self.client.call("close")
        self.host("rejoin-server")
        self.connect()

    def mute(self, muted, *people):
        self.client.send("setMuted:" + "".join(f"{self.online[p]},{int(muted)}," for p in people))
        self.sync()

    def answers(self):
        time.sleep(.08)  # ts_host answers after 30 ms
        self.sync()

    def held(self):
        text = self.host("mutes").split("|")[1].split()[1:]
        return {int(name[4:]) for name in text if int(name[4:]) >= FIRST}

    def expect(self, *people):
        held = self.held()
        assert held == set(people), f"held back: {sorted(held)}, expected: {sorted(people)}"


def refused(bench, *people):
    bench.mute(True, *people)
    bench.host("refuse-unmutes 1")
    bench.mute(False, *people)
    bench.answers()
    bench.host("refuse-unmutes 0")
    bench.expect(*people)


# ---------------------------------------------------------------- the server refuses
def refused_then_next_list(b):
    b.join(50)
    refused(b, 50)
    b.mute(False, 50)
    b.expect()


def refused_many_times(b):
    b.join(50)
    b.mute(True, 50)
    b.host("refuse-unmutes 1")
    for _ in range(5):
        b.mute(False, 50)
        b.answers()
        b.expect(50)
    b.host("refuse-unmutes 0")
    b.mute(False, 50)
    b.expect()


def refused_then_muted_again(b):
    b.join(50)
    refused(b, 50)
    b.mute(True, 50)
    b.expect(50)
    b.mute(False, 50)
    b.expect()


def refused_then_game_closes(b):
    b.join(50, 51)
    refused(b, 50, 51)
    b.client.call("close")
    time.sleep(.3)
    b.expect()


def refused_when_game_closes(b):
    b.join(50, 51)
    b.mute(True, 50, 51)
    b.host("refuse-unmutes 1")
    b.client.call("close")
    time.sleep(.3)
    b.host("refuse-unmutes 0")
    b.expect(50, 51)
    b.connect()  # the plugin lifts what is left as soon as the game is back
    b.expect()


def refused_then_talker_reconnects(b):
    b.join(50)
    refused(b, 50)
    b.rejoin(50)
    b.expect()
    b.mute(False, 50)
    b.expect()


def refused_then_player_mutes(b):
    b.join(50)
    refused(b, 50)
    b.host(f"player-mute {b.online[50]}")
    b.mute(False, 50)
    b.answers()
    b.mute(False, 50)
    b.expect(50)


def refused_reconnect_then_player_mutes(b):
    b.join(50)
    refused(b, 50)
    b.reconnect()
    b.expect()
    b.host(f"player-mute {b.online[50]}")
    b.mute(False, 50)
    b.expect(50)


def refusal_arrives_after_new_mute(b):
    b.join(50)
    b.mute(True, 50)
    b.host("delay-replies 250")
    b.host("refuse-unmutes 1")
    b.mute(False, 50)
    b.host("refuse-unmutes 0")
    b.mute(True, 50)
    time.sleep(.35)
    b.host("delay-replies 30")
    b.expect(50)
    b.mute(False, 50)
    b.expect()


# ---------------------------------------------------------------- TeamSpeak shows a mute a moment late
def unmuted_before_the_mute_shows(b):
    b.join(50)
    b.host("lag-flags 200")
    b.mute(True, 50)
    b.mute(False, 50)
    b.expect()
    time.sleep(.25)
    b.mute(False, 50)
    b.expect()


def quick_changes(b):
    b.join(50, 51)
    b.host("lag-flags 15")
    for step in range(61):
        b.client.send("setMuted:" + "".join(f"{b.online[p]},{step % 2}," for p in (50, 51)))
    b.sync()
    time.sleep(.05)
    b.mute(False, 50, 51)  # the game's next list
    b.expect()


# ---------------------------------------------------------------- no answer
def no_answer_then_player_mutes(b):
    # The connection dies before the server answers. What the player mutes afterwards is theirs.
    b.join(50)
    b.mute(True, 50)
    b.host("delay-replies 60000")
    b.mute(False, 50)
    b.reconnect()
    b.host("delay-replies 30")
    b.host(f"player-mute {b.online[50]}")
    b.mute(False, 50)
    b.expect(50)
    b.reconnect()
    b.mute(False, 50)
    b.expect(50)


def mute_comes_back_with_the_connection(b):
    # Game and TeamSpeak connection end together: TeamSpeak confirms the unmute, but mutes again after the reconnect. 51 is away when we come back.
    b.join(50, 51)
    b.mute(True, 50, 51)
    b.host("revive-mutes 1")
    b.client.call("close")
    time.sleep(.2)
    b.expect()
    b.leave(51)
    b.host("lose-server")
    b.host("revive-mutes 0")
    b.host("rejoin-server")
    b.connect()
    b.expect(51)
    b.join(51)
    b.mute(False, 50, 51)
    b.expect()


def player_unmutes_and_mutes_again(b):
    # The player lifts TRE's mute by hand, the game's list confirms it, then the player mutes: theirs
    b.join(50)
    b.mute(True, 50)
    b.host(f"player-unmute {b.online[50]}")
    b.mute(False, 50)
    b.host(f"player-mute {b.online[50]}")
    b.mute(False, 50)
    b.expect(50)
    time.sleep(1.1)  # TRE cannot tell whose it is when the connection ends within a second
    b.reconnect()
    b.mute(False, 50)
    b.expect(50)


# ---------------------------------------------------------------- reconnects
def talker_reconnects_twice(b):
    b.join(50)
    b.mute(True, 50)
    b.rejoin(50)
    b.rejoin(50)
    b.expect(50)
    b.mute(False, 50)
    b.expect()


def both_reconnect(b):
    b.join(50)
    b.mute(True, 50)
    b.rejoin(50)
    b.reconnect()
    b.mute(False, 50)
    b.expect()


def away_while_game_closes(b):
    b.join(50, 51)
    b.mute(True, 50, 51)
    b.leave(50)
    b.client.call("close")
    time.sleep(.3)
    b.expect(50)
    b.join(50)
    b.connect()
    b.expect()


def client_id_goes_to_someone_else(b):
    # TeamSpeak hands the ID of someone who left to the next one who joins, here someone the player has muted
    b.join(50, 51)
    b.host(f"player-mute {b.online[51]}")
    b.leave(51)
    b.mute(True, 50)
    old = b.online[50]
    b.leave(50)
    b.online[51] = old
    b.host(f"join {old} 51")
    b.mute(False, 51)
    b.expect(50, 51)
    b.join(50)
    b.mute(False, 50)
    b.expect(51)


def player_mutes_survive(b):
    b.join(50, 51, 52)
    b.host(f"player-mute {b.online[50]}")
    b.mute(True, 50, 51)
    b.rejoin(50)
    b.reconnect()
    b.mute(False, 50, 51, 52)
    b.client.call("close")
    time.sleep(.3)
    b.expect(50)
    b.connect()
    b.expect(50)


def many_talkers(b):
    people = range(100, 160)
    b.join(*people)
    b.mute(True, *people)
    b.expect(*people)
    b.host("refuse-unmutes 1")
    b.mute(False, *people)
    b.answers()
    b.host("refuse-unmutes 0")
    b.expect(*people)
    b.mute(False, *people)
    b.expect()
    b.mute(True, *people)
    b.reconnect(game_first=True)
    b.expect()


def unknown_clients(b):
    # IDs that are not on the server, not valid or our own must not disturb the rest of the list
    b.join(50)
    b.client.send(f"setMuted:0,1,-1,1,70000,1,999999999999,1,{b.online[50]},1,")
    b.sync()
    assert 50 in b.held()
    b.client.send(f"setMuted:0,0,-1,0,70000,0,,,x,y,{b.online[50]},0,")
    b.sync()
    b.expect()


# ---------------------------------------------------------------- random order
def random_order(b, seed):
    rng = random.Random(seed)
    people = list(range(50, 56))
    b.join(*people)
    theirs = set()  # muted by the player
    unsure = set()  # away when we reconnected: TRE only sees with the next list whether its mute is gone
    history = []
    for _ in range(70):
        away = [p for p in people if p not in b.online]
        here = list(b.online)
        person = rng.choice(here)
        action = rng.choices(["mute", "unmute", "list", "refuse", "accept", "slow", "leave", "join", "rejoin", "player",
                              "reconnect", "game", "wait", "lag"], [9, 9, 3, 3, 3, 1, 2, 4, 3, 4, .6, .6, 3, 1])[0]
        history.append((action, person))
        if action in ("mute", "unmute"):
            b.mute(action == "mute", *rng.sample(here, rng.randint(1, len(here))))
        elif action == "list":
            b.client.send("setMuted:" + "".join(f"{b.online[p]},{rng.randint(0, 1)}," for p in here))
            b.sync()
        elif action in ("refuse", "accept"):
            b.host(f"refuse-unmutes {int(action == 'refuse')}")
        elif action == "slow":
            b.host(f"delay-replies {rng.choice([0, 30, 120])}")
        elif action == "lag":
            b.host(f"lag-flags {rng.choice([0, 15, 60])}")
        elif action == "leave" and len(here) > 2:
            b.leave(person)
        elif action == "join" and away:
            b.join(rng.choice(away))
        elif action == "rejoin":
            b.rejoin(person)
        elif action == "player":
            shown = {int(n[4:]) for n in b.host("mutes").split("|")[0].split()[1:]}
            if person in theirs:
                b.host(f"player-unmute {b.online[person]}")
                theirs.discard(person)
            elif person not in shown:  # a talker shown as muted cannot be muted again
                if person in unsure:  # the game repeats its list every 5 s
                    b.mute(False, person)
                    unsure.discard(person)
                time.sleep(.15)
                b.host(f"player-mute {b.online[person]}")
                theirs.add(person)
        elif action == "reconnect":
            game_first = rng.random() < .5
            if theirs:
                time.sleep(1.1)  # see player_unmutes_and_mutes_again
            b.reconnect(game_first)
            unsure = {p for p in people if p not in b.online}
        elif action == "game":
            b.client.call("close")
            time.sleep(.2)
            b.connect()
        elif action == "wait":
            time.sleep(.05)
    # Everyone is back and near, the server accepts everything: two of the game's lists put it right
    b.host("refuse-unmutes 0")
    b.host("delay-replies 0")
    b.host("lag-flags 0")
    time.sleep(.2)
    b.join(*(p for p in people if p not in b.online))
    for _ in range(2):
        b.mute(False, *people)
        b.answers()
    held = b.held()
    assert held == theirs, f"seed {seed}: held back {sorted(held)}, muted by the player {sorted(theirs)}, {history}"


SCENARIOS = [refused_then_next_list, refused_many_times, refused_then_muted_again, refused_then_game_closes,
             refused_when_game_closes, refused_then_talker_reconnects, refused_then_player_mutes,
             refused_reconnect_then_player_mutes, refusal_arrives_after_new_mute,
             unmuted_before_the_mute_shows, quick_changes, no_answer_then_player_mutes,
             mute_comes_back_with_the_connection,
             player_unmutes_and_mutes_again, talker_reconnects_twice, both_reconnect, away_while_game_closes,
             client_id_goes_to_someone_else, player_mutes_survive, many_talkers, unknown_clients]


def main():
    build = Path(sys.argv[1]).resolve()
    wanted = sys.argv[2:]
    tests = [(s.__name__, s) for s in SCENARIOS if not wanted or s.__name__ in wanted]
    seeds = [int(w) for w in wanted if w.isdigit()] if wanted else range(1, 9)
    tests += [(f"random order {seed}", lambda b, seed=seed: random_order(b, seed)) for seed in seeds]
    failed = 0
    for name, test in tests:
        try:
            with tempfile.TemporaryDirectory(prefix="tre_tests_") as root, ExitStack() as stack:
                test(Bench(Client(build, Path(root), 1, stack)))
            print(f"  PASS {name}", flush=True)
        except Exception as error:  # the other scenarios still say something
            failed += 1
            print(f"  FAIL {name}: {type(error).__name__} {error}", flush=True)
    print(f"{failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
