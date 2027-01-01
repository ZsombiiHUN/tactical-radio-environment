---
title: Rescue Beacon and Direction Finder
---

A downed pilot or a lost patrol switches on the **RB-2** rescue beacon. Their own side gets the position by satellite, and anyone with a **DF-2** homing receiver, the enemy included, can walk to the signal. Both are items for the uniform, vest or backpack and need no TeamSpeak.

## RB-2 rescue beacon

Open it from the scroll menu, the inventory (right-click), ACE self-interaction or a key you set under **Configure Addons → TRE**. It works like the real AN/URT-44: one mode knob, one lamp.

| Knob | What it sends |
| --- | --- |
| OFF | Nothing |
| 2-BCN | A homing signal on 121.5 and 243 MHz at the same time, 500 mW on each |
| 406 | A distress message with the position, to satellites. It cannot be tracked with a DF-2 |
| 3-BCN | Both |

Left-click the knob for the next position, right-click for the one before. To leave OFF, hold the mouse button for a second, so nobody calls the rescue by accident.

The lamp repeats its blinking every three seconds: one green blink for 121.5 / 243 MHz, then four for 406 MHz. Those four are green while the beacon can see the sky and red while it cannot. **TEST** shows the same with the knob at OFF and sends nothing.

### Satellite alert (406 and 3-BCN)

After a delay (60 seconds by default) everyone on the side of the player who switched the beacon on gets a message and a mark on the map with the name, the position and the time. The mark moves with the beacon every 50 seconds and disappears ten minutes after the last message. The other sides learn nothing.

Inside a building, under a bridge or under water the message waits until the beacon sees the sky again. Jammers do not stop it.

### Leaving it on the ground

**Deploy active RB-2 on the ground** in the scroll menu, or dropping it from the inventory, marks the spot while you move on. Picking it up switches it off. A carried beacon goes on while you are unconscious and stops when you die, leave or lose it. In a vehicle's or crate's cargo it is off.

## DF-2 homing receiver

Turn slowly until the bar is longest and the reading highest, then walk that way and sweep again. The number in the box is your own heading, the strip beside it a compass. It never shows a direction or distance to the beacon: with a signal that weakens behind hills and buildings, finding it is your job. A powered DF-2 stays on the screen while you walk.

| Key | Function |
| --- | --- |
| PWR | On or off |
| MHZ | 243 or 121.5 MHz. Try the other one when a jammer covers the first |
| VOL | Tone: mute, low or high. The pulses come faster as the signal gets stronger |
| ATT | 0, 20 or 40 dB less sensitive, for the last metres when the bar is full |
| PEAK | Keeps the strongest reading on the bar for four seconds |
| LT | Display light |

Analog radios tuned to 121.5 or 243 MHz also hear the beacon, with TeamSpeak. Each player sets how loud under **Addon Options → TRE → Emergency beacons → Radio beacon tone**.

## Mission setup

```sqf
this addItem "TRE_EmergencyBeacon";
this addItem "TRE_DirectionFinder";
```

Server settings, **Addon Options → TRE → Emergency beacons**:

- **Satellite alert (406 MHz)**: off means the messages are never delivered, and the lamp shows red in those modes. 2-BCN is not affected.
- **Satellite alert delay**: 0 to 900 seconds from switching on to the first message.

`TRE_BeaconStation` is the beacon as an object for the editor. It sends nothing by itself. Register it, or any other object, on the server:

```sqf
[rescueStation] call tre_api_fnc_addBeacon;                         // 121.5 and 243 MHz, 500 mW, on
[wreck, [121.5, 243], 500, false] call tre_api_fnc_addBeacon;       // the same, switched off
[convoyTruck, 150, 2000] call tre_api_fnc_addBeacon;                // one frequency of your own, 2 W
[rescueStation, false] call tre_api_fnc_setBeaconState;
[rescueStation] call tre_api_fnc_removeBeacon;
```

Each call returns whether it worked. One beacon per living object, one to four frequencies from 30 to 512 MHz, 1 to 5000 mW. Registered beacons only send homing signals, not satellite alerts. To track a frequency of your own, start the DF-2 on the player's machine with `[150] call tre_sys_beacon_fnc_toggleReceiver`.

A mission that whitelists remote execution in its `description.ext` has to allow `tre_sys_beacon_fnc_requestMode` and `tre_sys_beacon_fnc_dropBeacon` with `allowedTargets = 2`.

Each player's game works out up to four signal paths per second, so with many beacons on one frequency the readings refresh more slowly.
