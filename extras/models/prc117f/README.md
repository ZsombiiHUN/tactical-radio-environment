# AN/PRC-117F Field Edition

![Field-worn receiver and battery case](Overview.png)
![Keypad, display and front-panel connectors](Panel.png)

Open AN-PRC-117F-Field.blend in Blender 5.2 for editing or import AN-PRC-117F-Field.glb for inspection. Both files include the textures. The display is off and the controls are static.

The GLB contains eight assemblies, 205,481 triangles and 12 embedded images. Its overall dimensions including the tether are approximately 268 x 344 x 81 mm (width x depth x height). The front panel follows photographs of the 117F. Rear and side details remain approximate.

## TRE panel

The panel uses TRE and FIELD 117 markings across the field, clean and Lite variants.

The PRC-117F dialog uses an orthographic render of the field model. The live LCD, keys and selector share a 2048 x 1024 coordinate system. The original source files stay static. The first run saves an editable copy named 117-TRE.blend beside the repository. Move that copy before rebuilding if you need a fresh rig.

The keypad uses Arial Narrow Bold. Set PRC117_FONT to the font file path outside Windows. Set PRC117_PREVIEW=1 for a PNG-only preview beside the repository.

From the repository root with Blender 5.3, HEMTT and ImageMagick on PATH, run

~~~sh
blender -b --factory-startup --disable-autoexec extras/models/prc117f/AN-PRC-117F-Field.blend --python-exit-code 1 -P extras/models/prc117f/render_panel.py
~~~

The faceplate labels and outlines share a faded print pattern. The logos have more chipped paint, and the selector index wears with the rotating dial.

The renderer varies rubber polish and ink wear per key, with heavier wear on VOL, PRE, CLR, ENT and the arrow keys. The wear pattern uses the local coordinates of each control so it moves with the cap.

Each key moves along local Z. VOL and PRE tilt around local X. The dial rotates around local Z. The script renders the face, eight selector positions and 18 pressed states into addons/sys_prc117f/Data/panel. Keep KEY_RECT centres in prc117f_RadioDialog.hpp in sync with any geometry changes.

In Arma, left and right clicks step the selector in opposite directions. Test OFF, PT and CT, then each key, including rapid presses and both halves of each rocker. The remaining selector positions retain TRE's invalid-mode behavior. Check the LCD at 4:3, 16:9 and ultrawide.

## Arma 3 world model

![Field model and game model under the same light](WorldModel.png)

build_world_model.py builds addons/sys_prc117f/Data/Models/PRC117F.p3d and its textures. It makes a new mesh and bakes the field model onto it, so pins, screws, knurling, lettering and wear are in the textures. Corrections from reference photos are applied to the open copy only. field_finish.py replaces the paint with an even olive that is chipped along the edges, turns the black section borders into moulded grooves, wears the handles to bare metal and gives the connectors round notched flanges. The build script adds solid arrow symbols and a keypad unit that stands further out.

| LOD | Triangles |
| --- | --- |
| 1 | 20,880 |
| 2 | 9,382 |
| 3 | 2,574 |
| 4 | 879 |

The model also has a closed shadow volume and a collision LOD, and uses two 2048 x 2048 texture sets. From the repository root with HEMTT on PATH, run

~~~sh
blender -b --factory-startup --disable-autoexec extras/models/prc117f/AN-PRC-117F-Field.blend --python-exit-code 1 -P extras/models/prc117f/build_world_model.py
~~~

The options are listed at the top of the script. The model has not been checked in Arma yet: look at the pose on the ground, the shine in sunlight and the direction of the engraved detail. If raised detail looks sunken, set GREEN_UP to False and build again.

## Proposed follow-ups

1. **Build a complete field assembly.** Fit a BA-5590/U or BB-2590/U, an H-250 handset with coiled cable and a folding blade antenna. Check plug clearances and cable routing against the carry handles.
2. **Connect the controls to TRE.** Extend the dialog controls to the world model and animate dust covers and battery changes. Drive the LCD and backlight from radio state and check readability under NVGs.
3. **Finish the Arma 3 version.** Check the world model in the editor, then add ACE interactions.
4. **Expand deployment options.** Try a MOLLE carrier, a ground setup with SATCOM antenna, and a vehicle rack with external power. Add headset and PTT options.
5. **Refine the finish.** Verify the rear plate and fasteners against additional photos. Test 4K textures for close-ups, interchangeable wear levels, tape and handwritten callsigns.
