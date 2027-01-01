# RB-2, DF-2 and RJ-1

The source of the three devices in `addons/sys_beacon` and `addons/sys_jamming/data`: 3D models, textures, panel pictures,
turning knobs, lamps and icons. Everything is made by scripts, there is no `.blend` file to edit by hand.

![The panels in Arma](InGame.jpg)
![The game models](Models.jpg)
![DF-2: the model, and in the hands in Arma](DF2.jpg)

None of the three is a copy of one real unit. The RB-2's knob, its positions and its lamp follow the label of the AN/URT-44;
its blinking is faster than the real one. The RJ-1 has knobs, lamps and band antennas because no soldier-worn jammer on
public photos has a screen; the case is our own design. The DF-2 is held like the Rohde & Schwarz HE400, a handheld direction
finding antenna with a grip and a trigger. Two crossed loops are a classic direction finder: one in the aiming plane for the
strongest signal, one across it for the silent point. The built-in screen, the battery and the grip below the body, so that it
fits Arma's pistol poses, are our own design.

You need Blender 5.3 (run.sh has the path), Python with NumPy and Pillow, and HEMTT on the PATH. The helpers for materials
and shapes, and the letters of the screen, are in [prc163](../prc163/).

| To change | Edit | Then run (`rb2`, `df2` or `rj1`) |
| --- | --- | --- |
| Shape, materials, lettering | `rb2.py`, `df2.py`, `rj1.py` | `S=world.py bash run.sh rb2 blank size=2048` (one to two minutes), then copy the `.p3d`, `.rvmat` and the four `.paa` files from `work/rb2` |
| Panel picture and icon | the same | `bash run.sh rb2 blank Plate Icon` |
| Turning knobs | the same, positions in `KNOBS` and `knobs.py` | `S=knobs.py bash run.sh rb2 blank` |
| Panel files, lamp glow, screen glass, places to click | `panels.py` | `python panels.py ../../..`, after the two steps above. It writes straight into `addons` |
| A look at it | | `bash run.sh rb2 draft Hero Close Back Top`, DF-2: `bash run.sh df2 draft Hero Side Front Eye Close` |
| A look at the baked DF-2 | | `S=check.py bash run.sh df2`, writes `work/df2/check.png` |

The DF-2 takes about seven minutes. It is a weapon model: `WX`, `WY` and `WZ` in `world.py` put its grip into the hand, and the
point `eye` is the camera when aiming. Copy `df2_screen.rvmat` too. Its screen has no picture file: the texture in the P3D is the
display `TRE_sys_beacon_screen` from `Displays.hpp`, which `fnc_renderFinder.sqf` draws.

Run one Blender job at a time. `build.py` looks best with an outdoor HDR at `../prc163/env/sky.hdr` (not included).
