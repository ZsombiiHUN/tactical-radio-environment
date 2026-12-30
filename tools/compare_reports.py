#!/usr/bin/env python3
"""Compares the radio reports of two players (TRE > Show radio report, or #trereport in chat) and says what went wrong
between them: transmissions one sent that never reached the other's game, settings the two games disagree on, and the
reason for everything that was not heard. Reads the pasted text or a whole RPT file (the last report in it counts).

    python tools/compare_reports.py first.txt second.txt
    python tools/compare_reports.py --self-test
"""
import re
import sys

FORMAT = 1
START, END = "TRE RADIO REPORT, format ", "END OF TRE RADIO REPORT"
SLACK = 3.0  # s, the start message travels and serverTime differs a little between machines


def read(text):
    lines = [re.sub(r"^\s*\d{1,2}:\d\d:\d\d ", "", line).strip() for line in text.splitlines()]
    lines = [line for line in lines if line]
    starts = [i for i, line in enumerate(lines) if line.startswith(START)]
    if not starts:
        raise ValueError("no TRE radio report found")
    lines = lines[starts[-1]:]
    if END in lines:
        lines = lines[:lines.index(END)]
    version = int(lines[0][len(START):])
    if version != FORMAT:
        raise ValueError(f"report format {version}, this tool reads {FORMAT}")
    report = {"info": lines[1:5], "sent": [], "from": [], "found": []}
    for line in lines:
        if line.startswith("- "):
            report["found"].append(line[2:])
        if not line.startswith("#"):
            continue
        part = [p.strip() for p in line[1:].split(" | ")]
        item = {"time": float(part[1][1:]), "clock": part[2], "length": float(part[3][:-1]), "tx": part[4].lower(), "txText": part[5]}
        if part[0] == "SENT":
            report["sent"].append(item)
        else:
            heard, total = part[10].split()[1].split("/")
            item.update(distance=part[6], rx=part[7], rxText=part[8], signal=part[9], heard=int(heard), total=int(total),
                        code=part[11], why=part[12])
            report["from"].append(item)
    return report


def compare(first, second):
    """One line per finding."""
    result = []
    for a, b, sender, listener in ((first, second, "Player 1", "Player 2"), (second, first, "Player 2", "Player 1")):
        for sent in reversed(a["sent"]):
            head = f"{sent['clock']} {sender} -> {listener} ({sent['tx']}, {sent['length']:.1f}s): "
            match = [r for r in b["from"] if r["tx"] == sent["tx"] and abs(r["time"] - sent["time"]) <= SLACK]
            if not match:
                times = [r["time"] for r in b["from"] + b["sent"]]
                if times and sent["time"] < min(times) - SLACK:
                    continue  # older than what the other report still holds
                result.append(head + f"NEVER REACHED {listener}'s game. Voice link problem (TeamSpeak channel, plugin) or a TRE bug.")
                continue
            got = min(match, key=lambda r: abs(r["time"] - sent["time"]))
            if got["txText"] and sent["txText"] and got["txText"] != sent["txText"]:
                result.append(head + f"THE GAMES DISAGREE about the sender's radio: '{sent['txText']}' against '{got['txText']}'. "
                              "Normal within 5 s of changing the radio (TRE sends changes that late), later a TRE bug.")
            if got["heard"]:
                result.append(head + f"heard, {got['signal']}, {got['distance']}")
            else:
                result.append(head + f"NOT HEARD: {got['why']} Sender {sent['txText']}; listener {got['rxText']}; {got['signal']}, {got['distance']}")
    return result or ["No transmission is in both reports: were they made in the same session, soon after the problem?"]


def self_test():
    def report(*lines):
        return read("\n".join(["19:02:11 " + START + "1", "a", "b", "c", "d", *("19:02:11 " + line for line in lines), END]))
    tx = "TX 51.00000 FM plain tone 250.3 5000mW"
    sent = "#SENT | T{} | 18:00:0{} UTC | 3.0s | ACRE_PRC152_ID_1 | " + tx
    got = "#FROM | T{} | 18:00:0{} UTC | 3.0s | ACRE_PRC152_ID_1 | {} | 3340m | ACRE_PRC152_ID_2 | RX 51.50000 FM plain tone 250.3 | - | heard {}/9 | {} | Why."
    other = "#SENT | T1.0 | 18:00:00 UTC | 1.0s | ACRE_PRC152_ID_2 | " + tx
    a = report(sent.format("10.0", 1), sent.format("20.0", 2), sent.format("30.0", 3), sent.format("40.0", 4))
    b = report(got.format("10.4", 1, tx, 9, "heard"), got.format("20.1", 2, tx, 0, "frequency"), got.format("40.0", 4, tx.replace("51.0", "52.0"), 0, "frequency"), other)
    text = "\n".join(compare(a, b))
    for expected in ("heard, -", "NOT HEARD: Why.", "18:00:03 UTC Player 1 -> Player 2 (acre_prc152_id_1, 3.0s): NEVER REACHED", "THE GAMES DISAGREE"):
        assert expected in text, (expected, text)
    assert text.count("NEVER REACHED") == 1, text
    print("compare_reports: ok")


def main():
    if sys.argv[1:] == ["--self-test"]:
        self_test()
        return 0
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    reports = []
    for path in sys.argv[1:]:
        with open(path, encoding="utf-8-sig", errors="replace") as file:
            reports.append(read(file.read()))
    for number, report in enumerate(reports, 1):
        print(f"Player {number}")
        print("\n".join("  " + line for line in report["info"] + report["found"]))
    print("\nBetween them, oldest first")
    print("\n".join("  " + line for line in compare(*reports)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
