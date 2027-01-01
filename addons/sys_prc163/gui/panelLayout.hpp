// AN/PRC-163 panel: the rendered face (data\panel_ca.paa) with the display and the clickable regions on top.
// Written by extras/models/prc163/layout.py from the measures of the 3D model. Rectangles are parts of the picture
// (left, top, width, height, 0 to 1). The picture is PANEL_SIZE screen heights high and square on every screen.
#define PANEL_SIZE 1.08
#define PANEL_TOP -0.5746
#define PANEL_X(value) QUOTE(0.5 + ((value) - 0.5) * PANEL_SIZE * 0.75 * safeZoneH)
#define PANEL_Y(value) QUOTE(0.5 + (PANEL_TOP + (value) * PANEL_SIZE) * safeZoneH)
#define PANEL_W(value) QUOTE((value) * PANEL_SIZE * 0.75 * safeZoneH)
#define PANEL_H(value) QUOTE((value) * PANEL_SIZE * safeZoneH)
#define PANEL_BOX(px,py,pw,ph) x = PANEL_X(px); y = PANEL_Y(py); w = PANEL_W(pw); h = PANEL_H(ph);

#define PANEL_FACE PANEL_BOX(0,0,1,1)
#define PANEL_KEY1 PANEL_BOX(0.38070,0.74819,0.06139,0.05143)
#define PANEL_KEY2 PANEL_BOX(0.44968,0.74819,0.06139,0.05143)
#define PANEL_KEY3 PANEL_BOX(0.51994,0.74819,0.06139,0.05143)
#define PANEL_KEYCLEAR PANEL_BOX(0.59146,0.74819,0.06139,0.05143)
#define PANEL_KEY4 PANEL_BOX(0.38070,0.80495,0.06139,0.05143)
#define PANEL_KEY5 PANEL_BOX(0.44968,0.80495,0.06139,0.05143)
#define PANEL_KEY6 PANEL_BOX(0.51994,0.80495,0.06139,0.05143)
#define PANEL_KEYENTER PANEL_BOX(0.59146,0.80495,0.06139,0.05143)
#define PANEL_KEY7 PANEL_BOX(0.38070,0.86171,0.06139,0.05143)
#define PANEL_KEY8 PANEL_BOX(0.44968,0.86171,0.06139,0.05143)
#define PANEL_KEY9 PANEL_BOX(0.51994,0.86171,0.06139,0.05143)
#define PANEL_KEY0 PANEL_BOX(0.38070,0.91847,0.06139,0.05143)
#define PANEL_FOCUS1 PANEL_BOX(0.44968,0.91847,0.06139,0.05143)
#define PANEL_FOCUS2 PANEL_BOX(0.51994,0.91847,0.06139,0.05143)
#define PANEL_KEYNEXT PANEL_BOX(0.59146,0.86218,0.06139,0.05331)
#define PANEL_KEYPREVIOUS PANEL_BOX(0.59146,0.91612,0.06139,0.05331)
#define PANEL_KNOBVOLUME PANEL_BOX(0.26456,0.07579,0.12658,0.14425)
#define PANEL_KNOBPRESET PANEL_BOX(0.60886,0.07579,0.12658,0.14425)
#define PANEL_KNOBVOLUME_PICTURE PANEL_BOX(0.24813,0.06813,0.16000,0.16000)
#define PANEL_KNOBPRESET_PICTURE PANEL_BOX(0.59188,0.06813,0.16000,0.16000)

// The glass of the display, 232 by 133 pixels. render places everything on it in those pixels.
#define LCD_GLASS PANEL_BOX(0.34304,0.49934,0.34430,0.19567)
// Font sizes: the cell of a small letter is 12 pixels high, that of a large one 18
#define LCD_SMALL PANEL_H(0.19567 * 12 / 133)
#define LCD_LARGE PANEL_H(0.19567 * 18 / 133)
