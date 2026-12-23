## Changes
- **TeamSpeak server tabs:** until the game connects, TRE runs on the server tab you have selected, not on the first one that connected. During a mission it stays on its tab; to move it, select the other tab and use **Plugins → TRE → Use TRE on this server tab**.
- **Unmute Clients setting removed:** it no longer did anything since RC4. TRE only lifts mutes it set itself; players you muted in TeamSpeak stay muted.
- **Radio performance:** finding the vehicle rack a radio is mounted in no longer searches every rack in the mission. Each radio's signal calculation did this search, so missions with many racked vehicles gain the most.

## Fixes
- **TeamSpeak channel switching:** the channel name and password settings now work with accented and other non-English letters, and with commas. A comma in the server name no longer cuts it off when TRE looks for the channel that matches it.
- **Ghost transmissions:** a player who loses TeamSpeak, leaves, is kicked or changes channel while transmitting no longer keeps the radio channel busy for everyone else.
- **TeamSpeak reconnects:** losing the TeamSpeak server while unconscious or dead no longer leaves your microphone muted after the reconnect. If TRE's server tab disconnects, selecting another connected tab brings TRE back.
- **Extension log:** writing to `logs\tre_dll.log` from several threads at once is now safe. The log stays below 1 MB, and the previous one is kept as `tre_dll.1.log`.
- **Radio performance:** when another player changes a setting on a radio you can't hear, your game no longer recalculates every radio talker.

## Fixes
- **Radio volume between transmissions:** changing the volume while nobody was transmitting could leave the next transmission at the old volume (since 1.1.0).
- **Scripting API:** `setPresetData` works again. It ignored the preset data it was given and still reported success. It now also creates new presets, and returns `false` for invalid input.
