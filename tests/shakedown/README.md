# Shakedown checks

Small in-game checks, one file each in `checks`, run with [Shakedown](https://github.com/casvanluijtelaar/shakedown).
They need no TeamSpeak. The first lines of a check name the setup it runs in:

| Setup | What starts | For |
|---|---|---|
| `sp` | Singleplayer | Most checks |
| `ace` | Singleplayer with ACE3 | The ground spike antenna and other ACE items |
| `server-one` | Dedicated server, one game and a headless client | What the server decides |
| `mp` | Dedicated server and two games on one PC | Who sets up a radio or rack when several players are involved |

1. Build the mod and link its folder into the Arma 3 folder, for example as `@tre_test`. Use DLLs from a test build
   (`-DTRE_TEST_BUILD=ON`) and leave out `tre_steam*.dll`, which installs the plugin into the real TeamSpeak.
2. Create `shakedown.local.toml` in this folder (Git ignores it):

   ```toml
   game = 'C:\Program Files (x86)\Steam\steamapps\common\Arma 3'

   [mods.cba]
   path = 'C:\Program Files (x86)\Steam\steamapps\common\Arma 3\!Workshop\@CBA_A3'

   [mods.ace]
   path = 'C:\Program Files (x86)\Steam\steamapps\common\Arma 3\!Workshop\@ace'

   [mods.tre]
   path = 'C:\Program Files (x86)\Steam\steamapps\common\Arma 3\@tre_test'
   ```
3. Run `shakedown run --setup sp` in this folder, and the same with the other setups, one after the other. Each takes
   one to three minutes. Two games at once (`mp`) need a PC with enough graphics memory.
