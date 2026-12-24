## New
- **Antenna mast you carry on your back:** the OE-254/GRC, a 12 m VHF mast in its transit bag. Wear it, set it up, and connect your radio for more reach. A preview shows where it can stand, how long it takes and how far the cable reaches, and points to a free spot if there is one nearby. Works with or without ACE. Best from 30 to 88 MHz.
- **Remember radio channels and push-to-talk order:** opt in to start every mission, and every respawn, on your last channels and with your push-to-talk order. Two radios of the same model are remembered separately. Channels set by the mission go first. Edited presets and frequencies are not saved.

## Changes
- **AN/PRC-117F model:** the radio now has its own 3D model when it lies on the ground, with field wear, four levels of detail, a shadow and collision.
- **TeamSpeak server tabs:** until the game connects, TRE runs on the server tab you have selected, not on the first one that connected. During a mission it stays on its tab; to move it, select the other tab and use **Plugins → TRE → Use TRE on this server tab**.
- **Unmute Clients setting removed:** it no longer did anything since RC4. TRE only lifts mutes it set itself; players you muted in TeamSpeak stay muted.
- **Radio performance:** finding the vehicle rack a radio is mounted in no longer searches every rack in the mission. Each radio's signal calculation did this search, so missions with many racked vehicles gain the most. When another player changes a setting on a radio you can't hear, your game no longer recalculates every radio talker.
- **Server performance:** the check for radios that are still in use is about ten times faster with many radios in boxes, and mission start reserves 10,000 instead of 50,000 internal objects.
- **Vehicle racks without players:** `initVehicleRacks`, `addRackToVehicle` and `removeAllRacksFromVehicle` now wait for the first player who has finished loading. The functions that mount, unmount or remove a single rack return `false` if there is nobody.
- **Babel:** the third default language of the mission setup module is now called "Independent" (it was "Indepedent"). Scripts that use the old spelling must be changed.

## Fixes
- **SEM 52 SL:** it receives again. It had received nothing since 1.1.1.
- **Intercom key:** the first words after pressing it, up to about a second, are no longer lost for the crew and the infantry phone.
- **Talkers coming into range:** you now hear somebody who walks up to you while already talking, and a Zeus talking from the camera no longer sometimes stays silent.
- **TeamSpeak channel switching:** the channel name and password settings now work with accented and other non-English letters, and with commas. A comma in the server name no longer cuts it off when TRE looks for the channel that matches it.
- **Ghost transmissions:** a player who loses TeamSpeak, leaves, is kicked or changes channel while transmitting no longer keeps the radio channel busy for everyone else.
- **TeamSpeak reconnects:** losing the TeamSpeak server while unconscious or dead no longer leaves your microphone muted after the reconnect. If TRE's server tab disconnects, selecting another connected tab brings TRE back.
- **Lost voice connection:** if the connection to TeamSpeak drops while you or others transmit, the radio is free again once it is back. A radio key you still hold has to be pressed again.
- **Extension log:** writing to `logs\tre_dll.log` from several threads at once is now safe. The log stays below 1 MB, and the previous one is kept as `tre_dll.1.log`.
- **Radio volume between transmissions:** changing the volume while nobody was transmitting could leave the next transmission at the old volume (since 1.1.0).
- **Scripting API:** `setPresetData` works again. It ignored the preset data it was given and still reported success. It now also creates new presets, and returns `false` for invalid input.
- **Active radio:** picking up another radio no longer switches your active radio, also when you are using a vehicle rack.
- **Radio IDs:** a request the server did not answer no longer leaves you without a radio; the game asks again. If all IDs of a radio type are taken, you get a message.
- **Shared radios:** giving back your only radio no longer causes script errors, two players can no longer open the same radio at once, and a radio you pass on is free for its new user.
- **Vehicle racks:** dying in a vehicle no longer breaks the rack radios of the next one.
- **Infantry phone:** it now uses the intercom you select on vehicles where it covers only some of them. Every vehicle now has its phone in the right place; only the first one of each type had, the others let you walk 10 m from their middle before hanging up.
- **God Mode:** spectators are reached, the end sound plays, you can always stop talking, and messages to a group check the right group.
- **Ground spike antennas:** they now work with the AN/PRC-77 and SEM 70. Those radios showed "connected" but kept using their own antenna. An antenna is free again when the player connected to it leaves, and two players can no longer connect to it at the same moment. The cable length now also counts for a radio you only just picked up.
- **Antennas:** the gain now follows the direction and tilt of the antenna. The angles of antenna and signal were added up before, so a turned or tilted antenna could be too strong or too weak.
- **Terrain:** the terrain data stays loaded between missions on the same map. If loading fails, TRE uses level ground instead of the hills of the previous map.
- **Mod folder:** terrain and antenna data are found when the path has unusual characters or is very long.
- **TeamSpeak names in the API:** channel and server names with non-English letters or commas now reach the game correctly.
- **Scripting API:** `setPresetChannelData` works, the preset channel functions reject channels that do not exist, `isKindOf` recognises parent classes, and `babelSetupMission` no longer changes the array it is given.
- **Extension calls:** finished calls no longer pile up during a mission.
