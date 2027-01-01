# AN/PRC-163

The source of the PRC-163 in `addons/sys_prc163/data`: the 3D model, its textures, the panel picture, the icon, the display
and its two fonts. Modelled after public product photos. The covers on the right side and the back are a guess, because no
photo shows them. Everything is made by scripts, there is no `.blend` file to edit by hand.

![PRC-163](Preview.jpg) ![The panel in Arma](InGame.jpg)

You need Blender 5.3 (run.sh has the path), Python with NumPy, and HEMTT on the PATH.

| To change | Edit | Then run |
| --- | --- | --- |
| Display letters, frames, glass | `lcd.py`, `lcd_game.py` | `python lcd_game.py ../../../addons/sys_fonts ../../../addons/sys_prc163` |
| Shape, materials, lettering | `prc163.py` | `S=world.py bash run.sh blank` (bakes for about four minutes), then copy `work/radio/radio.p3d`, `radio.rvmat` and the four `.paa` files to `data` |
| Panel picture | `prc163.py` | `bash run.sh blank Plate`, then convert `renders/Plate.png` to `panel_ca.paa` with `hemtt utils paa convert` |
| Turning knobs | `prc163.py`, angles in `knobs.py` | `S=knobs.py bash run.sh blank`, then convert every `work/knobs/<name>.png` to `data/knobs/<name>_ca.paa`. It prints where the pictures sit, `layout.py` has the same numbers |
| Icon | `prc163.py` | `python lcd.py`, `bash run.sh draft lit page=home Icon`, then convert it to `icon.paa` |
| Places to click | `layout.py`, when a key moves | `python layout.py ../../../addons/sys_prc163/gui/panelLayout.hpp` |

Run one Blender job at a time. `build.py` looks best with an outdoor HDR at `env/sky.hdr` (not included); without it the room
is plain grey. The pictures in the mod were made with one.

`parts.py`, `common.py` and `sculpt.py` are general helpers for materials and shapes. `src_font` has two sizes of Terminus
4.49.3 (SIL OFL 1.1, see `addons/sys_fonts/TRE_LCD/OFL.txt`), used for the letters `lcd.py` does not draw.
