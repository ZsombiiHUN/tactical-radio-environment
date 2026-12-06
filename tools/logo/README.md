# TRE logo pipeline

The logo is a Blender render of the mod's own PRC-152 model with the TRE wordmark added.
Needs Python with Pillow, HEMTT on PATH and Blender (tested with 5.3).

```
python tools/logo/mlod2obj.py addons/sys_prc152/Data/Models/PRC152.p3d <work>
python tools/logo/prepare_prc152.py <work>/prc-152.png <work>/prc-152.png
blender -b -P tools/logo/render_hero.py -- <work>/PRC152.obj extras/logos/tre_hero_render.png 1024 256
python tools/logo/compose.py extras/logos/tre_hero_render.png extras/logos
```

`prepare_prc152.py` paints the radio maker's trademarks out of the texture copy and puts TRE on the LCD.
To only change the wordmark, run `compose.py` alone; the render is kept in `extras/logos/`.

Then convert to PAA (delete the old file first, HEMTT will not overwrite):

| PNG | PAA |
| --- | --- |
| `tre_large-logo.png` | `addons/main/tre_large-logo.paa` |
| `tre_logo_medium_ca.png` | `tre_logo_medium_ca.paa` |
| `tre_radio_logo.png` | `addons/sys_prc117f/Data/icons/tre_logo.paa`, `addons/sys_prc152/Data/icons/tre_logo.paa` |

`hemtt utils paa convert <png> <paa>`
