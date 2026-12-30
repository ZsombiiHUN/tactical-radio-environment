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
- The background follows how loud **you** speak, so a quiet microphone and a loud one get the same balance:
  - steady noise (engines, rotors, wind) stays about 14 dB under your voice, from the moment you press the button.
    Rumble too deep for a radio does not count, so a tank next to you does not turn the gunfire around you down;
  - while you speak it is turned down a further 6 dB, and comes back up in your pauses;
  - gunfire and explosions keep their punch but stay a little under your voice's peaks, so they cannot drown it out.
    Radios still duck the voice a little on loud bangs, like a real radio's audio compressor does;
  - distance stays audible: an explosion nearby gets a short boost, told by its sharp crack. A far one has lost that
    crack and gets none, and the listener's radio does not turn distant shots up while you pause. Engines are not
    boosted.
- **Vehicle crew on the intercom** (pilots, drivers, gunners; not passengers in firing-from-vehicle seats) talk through
  a noise-cancelling headset: the steady engine and rotor noise is turned down about 12 dB more. Sudden sounds such as
  a door gun firing still come through.
- Your own volume settings, earplugs and ACE hearing damage do not change how loud your background goes out:
  TRE makes up for them.

## When it pauses

Things the game plays that are not part of the battlefield are not sent. The background pauses while you have open:

- the map, any dialog or menu, the pause menu, the inventory;
- Zeus, spectator, the vanilla or ACE arsenal, ACE's interaction menu;

and while music plays (when your music volume is above zero).

Only music played as music (`playMusic`, triggers, Zeus) counts. A mission or mod that plays a song as a sound effect
(`playSound`, `playSound3D`, `say3D`) sends it out like any other sound, as TRE cannot tell the two apart.

After the map, a dialog, the inventory or the arsenal it stays paused for another 1.5 seconds. Some
[sound mods](sound-mods.md) play the rustle of the map or backpack while it closes.

ACE's ear ringing and heartbeat do not pause it: those sounds are too low or too high to go out on the radio (only
250-3800 Hz of the battlefield is sent), so the background keeps going in a firefight.

## When you hear nothing

The TeamSpeak plugin writes one line per radio transmission to `%LOCALAPPDATA%\Arma 3\tre_plugin.log`:

- the talker's log says whether the battlefield sound went out and, if not, why (setting, channel codec, a listener
  with an older TRE, the game's sound not captured), and at the end of the transmission how much went out and what
  paused it (`map`, `dialog`, `inventory`, `music`...);
- the listener's log says, at the end of each radio transmission, how loud the battlefield sound that arrived was.
  Sound going out on the talker's side but nothing arriving means it was lost on the way.

The game's RPT also gets a line each time the background pauses or resumes, with the reason.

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
| Battlefield sound on the radio: level | 0.5 | How loud the background goes out next to your voice. 1 is 6 dB louder, 0.25 is 6 dB quieter. |

## Troubleshooting

The plugin log (`%LOCALAPPDATA%\Arma 3\tre_plugin.log`) says why the background is not sent:

- `cannot capture the game's sound`: Windows is too old;
- `Radio background off: channel codec ...`: the TeamSpeak channel's codec or quality is too low.
