# TRE Beacon Hunt

Run `Play-Beacon-Hunt.cmd` from the directory above `@TRE-Field`. It loads CBA_A3 and this unsigned TRE build with its own local Arma profile. Alternatively, load only those mods and open **Singleplayer > Scenarios > TRE - Beacon Hunt**. The two instruments in this scenario work without TeamSpeak.

## Quick start

1. Turn your character slowly until the DF-2 shows its longest bar and the least negative dBm reading. The three digits at the bottom are your own heading. Walk that heading and sweep again. A weak signal can disappear behind you.
2. Open **DF-2** or **RB-2** in the scroll menu. Hover over the switches for help. Esc closes the panel. A powered DF-2 stays visible as you move.
3. For an immediate look, choose **Training | Place target at my feet** and look down. The red lamp flashes at close range. **New search** moves the target 200 to 350 metres away. Reach four metres to finish.
4. Switch the target to 121.5 MHz and retune your receiver. Try the 243 MHz jammer and target power switch separately. Allow a few seconds for the signal to update. The VR terrain is flat. Use hills in an Eden mission to test terrain loss.

## DF-2 homing receiver

| Key | Function |
| --- | --- |
| PWR | Switch the receiver and its on-screen display on or off. |
| MHz | Select 243 or 121.5 MHz. SEARCH means no usable signal. |
| VOL | Cycle mute, low and high. The DF-2 starts muted. With sound enabled, pulses get closer together as the signal strengthens. |
| ATT | Select 0, 20 or 40 dB attenuation. Use this when the bar fills at close range. The display shows A0, A20 or A40. |
| PEAK | Toggle four-second peak hold, indicated by P. A separate segment marks the previous peak as you turn away. |
| LT | Toggle the backlight. |

The meter estimates the strongest matching beacon along the direction you face. It uses TRE signal propagation, in-band jamming and a simulated handheld antenna pattern. It gives no target heading or range. With multiple transmitters, take readings from several positions.

## RB-2 rescue beacon

Select **MHz** in standby. Press **ARM**, then **SOS** within five seconds. Press **SOS** again to stop. **TEST** checks the display and lamp without transmitting. Anyone tuned to the frequency can receive the 500 mW signal. A receiver on the same player ignores that player's carried beacon.

Use **Deploy active RB-2 on the ground** on foot over an unobstructed surface, or drop the active item onto the ground from inventory. Pick it up to stop it. A carried signal continues through incapacitation and stops on death, disconnect or removal. Putting the beacon into a vehicle or storage crate stops the personal signal.

A compatible idle analog radio can also receive the beacon through TRE's TeamSpeak plugin. Adjust **Addon Options > TRE > Emergency beacons > Radio beacon tone** independently of VOL. Set the slider to zero to mute the tone.

## Mission setup

Give items via the Arsenal or the unit's Eden init field.

```sqf
this addItem "TRE_EmergencyBeacon";
this addItem "TRE_DirectionFinder";
```

Open either device through the scroll menu, inventory, ACE self-interaction or optional keybinds in **Configure Addons > TRE**. When using a mission remote execution allowlist, allow `tre_sys_beacon_fnc_requestToggle` and `tre_sys_beacon_fnc_dropBeacon` on the server only.

The editor model is `TRE_BeaconStation`. To control it or another mission object, register the object on the server after initialization. For an object named rescueStation, the following are separate examples.

```sqf
[rescueStation, 243, 500, true] call tre_api_fnc_addBeacon;
[rescueStation, false] call tre_api_fnc_setBeaconState;
[rescueStation, true] call tre_api_fnc_setBeaconState;
[rescueStation] call tre_api_fnc_removeBeacon;
```

Each call returns a boolean. One registration is allowed per living object. The API accepts 30 to 512 MHz and 1 to 5000 mW. For custom channels, start a powered-off DF-2 locally with e.g. `[150] call tre_sys_beacon_fnc_toggleReceiver`. The two front-panel channels simulate analog homing. The equipment does not implement satellite distress messaging.

The server publishes changes for joining clients. A client queues up to four propagation paths per second alongside voice traffic. Large numbers of transmitters increase update latency. The separate demo PBO is only needed for training.
