---
title: Radio Report
---

When you cannot hear someone on the radio, TRE can tell you why. The radio report lists the last transmissions and, for each one, whether you heard it and the reason if you did not: a different frequency, a different key or tone, a signal that was too weak, a radio that was off, and so on.

## Making a report

1. Try the radio again, so the problem is fresh. Both players should transmit for a few seconds. After changing a radio's settings, wait 5 seconds first: that is how long a change takes to reach the other players.
2. Type `#trereport` in chat, or press the key you set for **Show radio report** (Options > Controls > Configure Addons > TRE).
3. Click in the text, press `Ctrl+A` and `Ctrl+C`, and paste it where you asked for help.

**Send the report of both players.** Each game only knows why *it* heard something or not. With both, `python tools/compare_reports.py first.txt second.txt` also shows transmissions that never reached the other player.

The report is written to the [RPT file](https://community.bistudio.com/wiki/Crash_Files#Arma_3) as well (`%localappdata%\Arma 3`).

## What is in it

- TRE, plugin and Arma version, map, and whether TRE could read the map's terrain
- the settings that change radio signals and sound
- your map grid, height and vehicle
- your radios with their frequencies, tone, encryption and volume
- the last 40 transmissions of your own side, with distance (to the nearest 100 m), signal and result

It holds **no player names, player IDs, encryption keys or server details**, and never shows transmissions of other sides. Your position and frequencies are in it, so do not post it in public during a mission. Servers can turn the report off with the **Radio report** setting.
