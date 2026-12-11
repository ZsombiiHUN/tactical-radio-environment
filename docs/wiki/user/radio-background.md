---
title: Battlefield Sound on the Radio
---

When you talk on a radio, the sound of the battlefield around you goes out with your voice, the way a real
microphone would pick it up: gunfire, explosions, the engine of your vehicle, the rotor of your helicopter. The people
listening on the radio hear it through their radio's sound, so it sounds like it came over the air with your voice.

## How it works

- TRE's TeamSpeak plugin records only what **Arma** plays (Windows application loopback). TeamSpeak, Discord, music
  players and other programs are never picked up.
- It goes out in the same TeamSpeak voice stream as your voice, but moved above it (voice up to 9 kHz, battlefield
  sound at 11.75-15.3 kHz). Every listener's plugin takes the two apart again:
  - players standing next to you hear only your voice: they hear the battlefield themselves, so there is no echo;
  - radios get your voice and the battlefield sound.
- Only while you transmit on a radio. Direct speech, intercom and Zeus are not affected.
- Gunfire and explosions are held below your voice, so they cannot drown it out. Radios still duck the voice a little
  on loud bangs, like a real radio's audio compressor does.
- Your own volume settings, earplugs and ACE hearing damage do not change how loud your background goes out:
  TRE makes up for them.

## When it pauses

Things the game plays that are not part of the battlefield are not sent. The background pauses while you have open:

- the map, any dialog or menu, the pause menu, the inventory;
- Zeus, spectator, the vanilla or ACE arsenal, ACE's interaction menu;

and while:

- music plays (when your music volume is above zero);
- ACE plays its ear ringing (about 11 seconds after a loud bang) or your heartbeat (ACE Medical).

## Requirements

- **Talker:** Windows 11, or Windows 10 build 20348 and newer. On older Windows the background is not sent; you still
  hear everyone else's.
- **TeamSpeak channel:** Opus Voice at quality 5 or higher, or Opus Music at quality 3 or higher. Lower qualities do
  not carry the moved-up band well enough, so nothing is sent.
- **Everyone in the channel with TRE** needs a TRE version that understands it (1.1 and newer). While anyone in the
  channel has an older TRE, nobody sends the background (they would hear it as a hiss).

## Settings

In **Options → Addon Options → TRE** (set by the server or mission, the same for everyone):

| Setting | Default | What it does |
|---|:---:|---|
| Battlefield sound on the radio | On | Turns the feature on or off. |
| Battlefield sound on the radio: level | 0.5 | How loud the background goes out next to the voice. |

## Troubleshooting

The plugin log (`%LOCALAPPDATA%\Arma 3\tre_plugin.log`) says why the background is not sent:

- `cannot capture the game's sound`: Windows is too old;
- `Radio background off: channel codec ...`: the TeamSpeak channel's codec or quality is too low.
