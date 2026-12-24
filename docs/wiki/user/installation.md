---
title: Installation
---

{% include tip.html content="Steam or community-provided installation methods are recommended over manual setup for ease of use." %}

### Steam

- Subscribe to [TRE on Steam](https://steamcommunity.com/sharedfiles/filedetails/?id=3854366586) (make sure you are also subscribed to [CBA_A3](https://steamcommunity.com/sharedfiles/filedetails/?id=450814997)).
- In the Arma 3 Launcher enable CBA_A3 and TRE, and disable ACRE2.
- Close TeamSpeak 3 and launch Arma 3. TRE will try to copy its plugin to your TeamSpeak 3 plugins folder. A pop-up will appear describing what the process did.
- Launch TeamSpeak 3, enable the TRE plugin and disable the ACRE2 plugin in the `Tools -> Options -> Addons` window.


### Manpack instead of TeamSpeak

[Manpack](https://github.com/ZsombiiHUN/manpack) is an open-source voice app that TRE can use instead of TeamSpeak 3. Everyone on the game server has to use the same one.

- Install Manpack and start it once. Then start Arma 3 with TRE: it copies its plugin to `%APPDATA%\Manpack\plugins\`, also while Manpack is running.
- Manpack asks whether to switch the plugin on. It loads later updates of the plugin by itself.
- In Manpack, people in your channel who do not run TRE are marked `no TRE`. Click a person to see their TRE version and whether their game is connected.
- [Channel switching](ts-channel-switching.md) and [battlefield sound](radio-background.md) work as in TeamSpeak.
- TeamSpeak can stay installed. Only one voice app can be connected to the game: the first one that connects to a voice server gets it. TRE in the other one says so, and TeamSpeak keeps working without TRE until you disconnect Manpack and reconnect TeamSpeak.


### Manual

- Download `tre-<version>.zip` from the [latest release](https://github.com/ZsombiiHUN/tactical-radio-environment/releases/latest) and extract it to your hard drive.
- Delete any older `@tre` folder and use the `@tre` folder from the extracted `.zip` instead.
- _Proceed with Arma 3 Launcher or a manual Shortcut creation._

#### Arma 3 Launcher

- Launch the Arma 3 Launcher, go to the Mods menu, and choose `... (More) -> Add local mod`.
- In the dialogue that appears, select the `@tre` folder.
- Enable TRE and CBA_A3, and disable ACRE2.
- Launch Arma 3 in the Launcher.
- TRE will try to copy its plugin to your TeamSpeak 3 plugins folder. A pop-up will appear describing what the process did. You can also copy `@tre\plugin\tre_win64.dll` to `%APPDATA%\TS3Client\plugins\` yourself.
- Launch TeamSpeak 3, enable the TRE plugin and disable the ACRE2 plugin in the `Tools -> Options -> Addons` window.

#### Shortcut

- Create a new shortcut for Arma 3, or edit an existing one, and add `@tre` and `@CBA_A3` to the `-mod` parameter.
- Launch Arma 3 through the shortcut you created.
- TRE will try to copy its plugin to your TeamSpeak 3 plugins folder. A pop-up will appear describing what the process did.
- Launch TeamSpeak 3, enable the TRE plugin and disable the ACRE2 plugin in the `Tools -> Options -> Addons` window.

#### Dedicated servers

- Load `@tre` and `@CBA_A3` on the server as well. With `verifySignatures = 2`, copy the `.bikey` from `@tre\keys\` into the server's `keys` folder. Every release is signed with a new key, so replace the old one when you update.


### Configuration

You can configure TRE features to your needs. TRE uses the [CBA Settings System](https://github.com/CBATeam/CBA_A3/wiki/CBA-Settings-System), accessible via the in-game configuration. This applies to [server](https://github.com/CBATeam/CBA_A3/wiki/CBA-Settings-System#server-settings), mission and client settings.

Server administrators can get available settings using the [export/import features](https://github.com/CBATeam/CBA_A3/wiki/CBA-Settings-System#export-and-import-function). The options then need to go into [CBA's userconfig or an addon](https://github.com/CBATeam/CBA_A3/wiki/CBA-Settings-System#userconfig). Server settings can be configured to override specific mission settings.


### Troubleshooting

- **TRE is not connected to TeamSpeak / Manpack**  
Make sure to launch both Arma 3 (Steam) and TeamSpeak 3 or Manpack as admin, or neither.

- **Radio beeps not audible on dedicated server**  
Make sure your `server.cfg` has `"b64"` whitelisted in `allowedLoadFileExtensions[]` and `allowedPreprocessFileExtensions[]` if you are using that. Let your server administrator know if you have no idea what this means.

- **Insufficient client permissions `(failed on i_channel_needed_subscribe_power)`**
This does not affect TRE's functionalities. The TRE TeamSpeak plugin will subscribe to all channels in the TeamSpeak server, and if the TeamSpeak server contains any channels which have a higher `i_channel_needed_subscribe_power` value than what the client is granted then TeamSpeak will throw an error.
