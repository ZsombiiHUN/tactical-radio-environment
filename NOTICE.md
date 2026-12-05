# Notice

TRE (Tactical Radio Environment) is a modified version of ACRE2 (Advanced Combat Radio Environment 2),
Copyright IDI-Systems and the ACRE2 Team, https://github.com/IDI-Systems/acre2, licensed under GPLv3.
Changes made in this fork are listed in the git history after upstream commit 7974763.

## Files removed or replaced from ACRE2

Some ACRE2 files may only be distributed as part of ACRE2. TRE does not include them:

| ACRE2 files | Owner | What TRE does instead |
|---|---|---|
| Terrain height files (`*.fakewrp`) for CSLA, Global Mobilization, S.O.G. Prairie Fire, Spearhead 1944 and Western Sahara | CSLA studio, Vertexmacht, Savage Game Design, Heavy Ordnance Works, Rotators Collective | Removed. On these encrypted terrains TRE falls back to the Arcade signal model, which ignores terrain. The S.O.G. and Spearhead vehicle and backpack configs are kept. |
| VIC-3 intercom panel artwork (`addons/sys_intercom/vic3/data/`) | RanTa | Replaced with new artwork drawn by `tools/vic3_art.py`. |

## Branding

The ACRE and ACRE2 names and logos belong to their owners and are not used by TRE. The TRE logos are drawn by
`tools/logo_art.py`; source images are in `extras/logos/`.

## Other third-party code

See `docs/licenses/` and the LICENSE files inside `extensions/` for bundled libraries.
