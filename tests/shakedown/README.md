# Two-player checks

`tests/arma` has one client. These checks need two: they are about who sets up a radio or rack when several players are
involved. They run on a dedicated server with two game clients on one PC, with
[Shakedown](https://github.com/casvanluijtelaar/shakedown), and need no TeamSpeak.

1. Build the mod and link its folder into the Arma 3 folder, for example as `@tre_test`. Use DLLs from a test build
   (`-DTRE_TEST_BUILD=ON`) and leave out `tre_steam*.dll`, which installs the plugin into the real TeamSpeak.
2. Create `shakedown.local.toml` in this folder (Git ignores it):

   ```toml
   game = 'C:\Program Files (x86)\Steam\steamapps\common\Arma 3'

   [mods.cba]
   path = 'C:\Program Files (x86)\Steam\steamapps\common\Arma 3\!Workshop\@CBA_A3'

   [mods.tre]
   path = 'C:\Program Files (x86)\Steam\steamapps\common\Arma 3\@tre_test'
   ```
3. Run `shakedown run --setup mp` in this folder, about two minutes, `--setup sp` for singleplayer, and
   `--setup server-one` for a server with one game window and a headless client.
