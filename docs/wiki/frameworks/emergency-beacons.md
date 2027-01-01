---
title: Rescue Beacon and Direction Finder
---

A downed pilot or a lost patrol switches on the **RB-2** rescue beacon. Their own side gets the position by satellite, and anyone with a **DF-2** homing receiver, the enemy included, can walk to the signal. The RB-2 is an item for the uniform, vest or backpack, the DF-2 goes into the pistol slot. Neither needs TeamSpeak.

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

You hold the DF-2 like a pistol and aim it with the mouse. It fires nothing. Its own screen shows how strong the signal is in the direction you point it, from 0 to 999. It never shows a distance, a compass or the way to the beacon.

1. **PEAK**: turn until the number is highest. This tells you roughly where the beacon is, and that it is not behind you.
2. **NULL**: hold the trigger (fire button) and turn slowly until the number is *lowest*. That point is narrow: now you point exactly at the beacon. It is just as quiet exactly behind you, so always begin with PEAK.
3. Walk, and repeat. Two directions from two places, drawn on the map, cross at the beacon.

**MAX** and **MIN** on the screen keep the highest and lowest reading for six seconds, and the mark on the bar shows the same.

- **Close to buildings** the signal also arrives off the walls. The peak moves and the null gets shallow. Step into the open or compare several places.
- **Close to the beacon** the number stays near 999 and **FULL** blinks: turn up **ATT**.
- **Jammers** on the same frequency are heard from their own direction, without the beacon's tone, and can pull you to the wrong place. Try the other frequency, or go and find the jammer.

To change something, open the panel with the scroll menu, ACE self-interaction or the key **DF-2: panel** under **Configure Addons → TRE**. The same key takes it out of the holster. There is also a key for each control, which works while you aim.

| Control | Function |
| --- | --- |
| PWR / VOL | Off, and the tone at volume 1 to 3. The pulses get louder and faster as the signal gets stronger |
| ATT DB | 0, 20, 40 or 60 dB less sensitive |
| MODE | PEAK, or NULL without holding the trigger |
| MHZ | 243 or 121.5 MHz |
| LT | Display backlight |

It only works in your hands. In the holster it is silent.

Analog radios tuned to 121.5 or 243 MHz also hear the beacon, with TeamSpeak. Each player sets how loud under **Addon Options → TRE → Emergency beacons → Radio beacon tone**.

## Zeus module

**Modules → TRE → Rescue Beacon** works while the mission runs. Placed on an object (a pilot, a helicopter, a crate) it makes that object a beacon. Placed on the ground it puts an RB-2 there. The pilot may be an AI.

With [Zeus Enhanced](https://steamcommunity.com/sharedfiles/filedetails/?id=1779063631) loaded, a dialog asks for the settings. Place the module on the beacon again to change or remove it. Without Zeus Enhanced it is a standard beacon (121.5 and 243 MHz, 500 mW), and placing the module on it again removes it.

| Setting | What it does |
| --- | --- |
| Beacon | On or off, and **Remove** on an existing beacon |
| Frequency | 121.5 and 243 MHz, or only one of them |
| Power | 1 to 5000 mW. A real rescue beacon has about 500 |
| Weak battery | The signal drops out for 4 to 12 seconds now and then |
| Battery life | The beacon switches off after this many minutes, and drops out in the last fifth. 0 means no end. It runs down only while the beacon is on |

Every side hears it, so it can also be a race or a trap. Nothing on the DF-2 tells it apart from a player's beacon. A player's own RB-2 that is switched on cannot be changed from here.

## Mission setup

```sqf
this addItem "TRE_EmergencyBeacon";
this addWeapon "TRE_DirectionFinder"; // replaces the pistol
```

Server settings, **Addon Options → TRE → Emergency beacons**:

- **Reflections**: on by default. Off means buildings no longer change the direction the DF-2 shows.
- **Satellite alert (406 MHz)**: off means the messages are never delivered, and the lamp shows red in those modes. 2-BCN is not affected.
- **Satellite alert delay**: 0 to 900 seconds from switching on to the first message.

`TRE_BeaconStation` is the beacon as an object for the editor. It sends nothing by itself. Register it, or any other object, on the server:

```sqf
[rescueStation] call tre_api_fnc_addBeacon;                         // 121.5 and 243 MHz, 500 mW, on
[wreck, [121.5, 243], 500, false] call tre_api_fnc_addBeacon;       // the same, switched off
[convoyTruck, 150, 2000] call tre_api_fnc_addBeacon;                // one frequency of your own, 2 W
[rescueStation, false] call tre_api_fnc_setBeaconState;
[rescueStation] call tre_api_fnc_removeBeacon;
[wreck, true, 30] call tre_api_fnc_setBeaconBattery;                // weak battery, empty after 30 minutes
```

Each call returns whether it worked. One beacon per object, one to four frequencies from 30 to 512 MHz, 1 to 5000 mW. Registered beacons only send homing signals, not satellite alerts. People and vehicles keep their beacon when they are killed or destroyed, other objects lose it. To track a frequency of your own, tune the DF-2 on the player's machine with `[150] call tre_sys_beacon_fnc_tuneReceiver`.

A mission that whitelists remote execution in its `description.ext` has to allow `tre_sys_beacon_fnc_requestMode`, `tre_sys_beacon_fnc_dropBeacon` and `tre_sys_beacon_fnc_zeusRequest` with `allowedTargets = 2`.

Each player's game works out up to four signal paths per second, so with many beacons on one frequency the readings refresh more slowly.
