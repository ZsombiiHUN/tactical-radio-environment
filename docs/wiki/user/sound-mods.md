---
title: Sound Mods
---

TRE works with sound mods without a patch or a setting. Voices and radios run in the TeamSpeak plugin, apart from the
game's sound. Only the [battlefield sound on the radio](radio-background.md) comes from the game, so it sounds like the
mod you play with.

## Tested mods

Recorded in singleplayer with TRE and CBA, then played through the plugin's radio code: gunfire and mortar shells from
30 m to 2 km, a grenade, engines, footsteps, own shots and reloading. In each setup the voice attenuation values of all
vehicles and the ammunition loudness values that TRE reads were compared with vanilla.

| Mod | Result |
|---|---|
| JSRS SOUNDMOD 2025 | Works. Explosions up to about 300 m can be as loud as your voice. |
| Enhanced Soundscape | Works. |
| DynaSound 2 | Works. Explosions stay loud even at 2 km, see below. |
| Project SFX: Remastered | Works. |
| Project SFX: Footsteps | Works. |
| Unit Voice-overs | Works. |
| Zeus Immersion Sounds | Works. Its sounds were not played one by one. |
| RHS (USAF and AFRF) weapons and vehicles | Works. |

JSRS 2025, Enhanced Soundscape, Project SFX: Footsteps and Unit Voice-overs were tested together. Project SFX:
Remastered and Zeus Immersion Sounds were tested together as well, and RHS both alone and with JSRS 2025.

## Good to know

- **Distant explosions follow the mod.** The radio sends what the talker's game plays. DynaSound 2 plays a mortar shell
  at 2 km only about 11 dB quieter than one at 30 m, so it is loud on the radio too.
- **Everyone hears the talker's sound mod** on the radio, whatever they use themselves. Players do not need the same one.
- **Map and inventory sounds** that JSRS 2025 and Project SFX: Remastered play on closing do not go out: the
  battlefield sound stays paused for 1.5 seconds more.
- **Too loud or too quiet?** Change *Battlefield sound on the radio: level* in the [settings](settings.md).
