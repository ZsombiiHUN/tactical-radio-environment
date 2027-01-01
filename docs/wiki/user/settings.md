---
title: Settings and Keybinds
---

## Voice level

Your voice has five levels: whisper, quiet, normal, loud and shout. **Ctrl+Tab** steps to the next one (normal, loud, shout, whisper, quiet); holding **Tab** and scrolling picks one directly. Both show the same voice level display, which you can move or resize in the layout editor (Options → Game → Layout). Change the keys under Configure Addons in the controls menu. The server's voice curve determines how far you carry.

## Joystick and HOTAS buttons

Every TRE key, push-to-talk included, is also in the normal Arma 3 controls: **Options → Controls**, in the groups **TRE**, **TRE Intercom**, **TRE God Mode** and **TRE Zeus** at the bottom of the list. Bind joystick, HOTAS or pedal buttons there directly; the custom user actions are no longer needed. These are unbound by default and work next to the keys under Configure Addons, so do not bind the same button in both places. The one exception is *Clear Spectator Radios*, which is only under Configure Addons.

## Quick radio switch

Bind **Quick radio switch (hold)** under Controls → Configure Addons → TRE. While holding it, scroll to cycle radios, use Up/Down to step channels on supported radios and Left/Right to choose an ear. Home selects both ears. Release to resume normal controls.

## Radio receive sound

Enhanced Audio plays a short sound when a transmission starts, chosen per radio family under Radio receive sound: Tones (default), Static or the classic click. Encrypted channels have their own sound. Radios without a configured family keep the original click.

## All settings

All settings are in **Options → Addon Options → TRE**.

| Setting | Default | Who sets it | What it does |
|---|:---:|---|---|
| Room sound strength | 100% | Each player | Scales reverb with 3D Headphone Audio enabled. |
| 3D headphone intensity | 100% | Each player | Blends stereo panning and HRTF. |
| Radio noise level | 100% | Each player | Adjusts static and crackle independently of voice. |
| Radio sidetone | 0% | Each player | Plays a filtered copy of your microphone locally in the selected radio ear during PTT. |
| Allow showing who is talking on the radio | Off | Server | Permits a speaker list for decoded radio traffic. |
| Show who is talking on the radio | Off | Each player | Shows radio, channel and name. Choose left or right under Talker list side. Full-duplex and spectator overrides are excluded. |
| Analog squelch tail | On | Each player | Switch off to use a short click at the end of reception. |
| Headset radio ignores earplugs | On | Each player | ACE hearing protection leaves raised headsets clear. Injury and unconsciousness still apply. |
| Remember radio volume and ear | Off | Each player | Reuse your choices by model on newly issued radios, separately for M1 and M2. |
| Remember radio channels and push-to-talk order | Off | Each player | Newly issued radios start on your last channel, separately for the first and second radio of a model. PRC-77 and SEM 70 keep the dialled frequency. Channels set by the mission go first and are not saved. Edited presets and frequencies are not saved. |
| Starting voice level | Normal | Each player | How loud you speak at the start of a mission. Group leaders can have their own level under Starting voice level (group leader); by default it is the same. |
| Vehicle radio and intercom bar | Always | Each player | When to show the bar with the vehicle's radios and intercoms: always, only while you select an intercom network, or never. |
| Radio reminders | On | Each player | Blocked transmission reasons, a one-time PRC-163 tip and a reminder on first reception after lowering your headset. |
| Radio receive sound | Tones | Each player | Sound when a transmission starts. Tones: key-up tones per radio family. Static: short static bursts and clicks per radio family, a hiss and beep on encrypted channels. Classic click: the ACRE2 click. |
| Enhanced Audio | On | Each player | Realistic radio voice, muffling walls, distance and facing. Off gives the ACRE2 sound. |
| 3D Headphone Audio | On | Each player | HRTF placement and room sound. Turn it off for loudspeakers or surround sound. |
| Unconscious players cannot speak | On | Server | Mutes unconscious players. |
| Radios do not work underwater | On | Server | Blocks radios when your head is underwater. |
| Restrained players cannot use radios | On | Server | Blocks radios for handcuffed or surrendering players (ACE). |
| AI Voice Detection | 1 | Server | How well AI hears players talking: a normal voice carries about 15-30 m, a yell about 100-170 m. Hills, walls, vehicles, weather, engines and gunfire make it harder. 2 = 6 dB louder, 0.5 = 6 dB quieter, 0 = off. |
| Battlefield sound on the radio | On | Server | Gunfire, explosions and engines around a talker go out on the radio with their voice; players next to them do not hear it twice. Also: level. Needs Windows 11 and Opus Voice quality 5+. See [the wiki page](radio-background.md). |
| AN/PRC-163 band limits | Off | Server | Each channel of the AN/PRC-163 only receives and transmits in its own frequency bands (M1: 30-512 MHz, M2: 225-450 MHz). Off: both channels use every preset. |
| Antenna mast setup time | 60 s | Server | Time one person needs to set up or pack an antenna mast, 5 to 900 s. A teammate within 6 m saves 40%. |
| Jamming | On | Server | Jammers placed by the mission or Zeus degrade radios. Also: jammer strength, cut-off distance (5 km), whether jammers affect every side, range of each kind of radio under jamming, which players may add jammers. |

With 3D Headphone Audio on, turn off TeamSpeak's and Windows' own 3D sound (for example Windows Sonic) so it is not applied twice.

See the [TMF example and JSRS test notes](tmf-jsrs.md) for multiplayer setup and test results, and [Sound Mods](sound-mods.md) for the sound mods tested with TRE.
