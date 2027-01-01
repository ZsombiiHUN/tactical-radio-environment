#include "gui\panelLayout.hpp"

class RscPicture;
class RscText;
class RscButton;

// Texts are centred: render moves each one so that its letters sit on the pixels of the display, whatever the interface size.
class GVAR(LcdText): RscText {
    idc = -1;
    style = 2;
    shadow = 0;
    font = "TRE_LCD";
    colorText[] = {LCD_INK};
    text = "";
    sizeEx = LCD_SMALL;
    LCD_GLASS
};

class GVAR(LcdLarge): GVAR(LcdText) {
    font = "TRE_LCDL";
    sizeEx = LCD_LARGE;
};

class GVAR(LcdBar): RscText {
    text = "";
    colorBackground[] = {LCD_INK};
    LCD_GLASS
};

class GVAR(LcdPicture): RscPicture {
    colorText[] = {LCD_INK};
    text = "";
    LCD_GLASS
};

class GVAR(Hit): RscButton {
    text = "";
    shadow = 0;
    borderSize = 0;
    colorBackground[] = {0, 0, 0, 0};
    colorBackgroundActive[] = {0, 0, 0, 0};
    colorBackgroundDisabled[] = {0, 0, 0, 0};
    colorFocused[] = {0, 0, 0, 0};
    colorShadow[] = {0, 0, 0, 0};
    colorBorder[] = {0, 0, 0, 0};
};

class GVAR(Panel) {
    idd = PANEL_IDD;
    movingEnable = 0;
    onUnload = QUOTE(['closeGui'] call EFUNC(sys_data,guiInteractEvent));

    class controlsBackground {
        class Face: RscPicture {
            idc = -1;
            text = QPATHTOF(data\panel_ca.paa);
            colorText[] = {1, 1, 1, 1};
            PANEL_FACE
        };
        class KnobVolumePicture: RscPicture {
            idc = IDC_KNOB_VOLUME;
            text = QPATHTOF(data\knobs\volume_0_ca.paa);
            PANEL_KNOBVOLUME_PICTURE
        };
        class KnobPresetPicture: RscPicture {
            idc = IDC_KNOB_PRESET;
            text = QPATHTOF(data\knobs\preset_0_ca.paa);
            PANEL_KNOBPRESET_PICTURE
        };
        class Backlight: RscPicture {
            idc = IDC_LCD_BACKLIGHT;
            text = QPATHTOF(data\lcd_ca.paa);
            LCD_GLASS
        };
        // Lines, tabs and stripes of the page. render sets lcd_home1_ca, lcd_home2_ca or lcd_page_ca.
        class Frame: GVAR(LcdPicture) {idc = IDC_LCD_FRAME;};
        class Volume: GVAR(LcdBar) {idc = IDC_LCD_VOLUME;};
        class Meter: GVAR(LcdBar) {idc = IDC_LCD_METER;};
        class Cursor: GVAR(LcdBar) {idc = IDC_LCD_CURSOR;};
        class Track: GVAR(LcdBar) {idc = IDC_LCD_TRACK;};
        class Thumb: GVAR(LcdBar) {idc = IDC_LCD_THUMB;};
        // render sets dir_tx_ca / dir_rx_ca, or no texture when the receiver is idle.
        class Direction: GVAR(LcdPicture) {idc = IDC_DIRECTION;};
        class Clock: GVAR(LcdText) {idc = IDC_CLOCK;};
        class Crossband: GVAR(LcdText) {idc = IDC_CROSSBAND;};
        class SoftLeft: GVAR(LcdText) {idc = IDC_SOFT_LEFT;};
        class Message: GVAR(LcdText) {idc = IDC_MESSAGE;};
        class SoftRight: GVAR(LcdText) {idc = IDC_SOFT_RIGHT;};
        class Banner: GVAR(LcdText) {idc = IDC_BANNER;};
        class TabOneCrypto: GVAR(LcdText) {idc = IDC_TAB_CRYPTO_FIRST;};
        class TabTwoCrypto: GVAR(LcdText) {idc = IDC_TAB_CRYPTO_FIRST + 1;};
        class Ear: GVAR(LcdText) {idc = IDC_EAR;};
        class Waveform: GVAR(LcdText) {idc = IDC_WAVEFORM;};
        class Channel: GVAR(LcdLarge) {idc = IDC_CHANNEL;};
        class TypeValue: GVAR(LcdLarge) {idc = IDC_VALUE_FIRST;};
        class TrafficValue: GVAR(LcdLarge) {idc = IDC_VALUE_FIRST + 1;};
        class ModValue: GVAR(LcdLarge) {idc = IDC_VALUE_FIRST + 2;};
        class ChannelValue: GVAR(LcdLarge) {idc = IDC_VALUE_FIRST + 3;};
        class KeyValue: GVAR(LcdLarge) {idc = IDC_VALUE_FIRST + 4;};
        class TypeLabel: GVAR(LcdText) {idc = IDC_LABEL_FIRST;};
        class TrafficLabel: GVAR(LcdText) {idc = IDC_LABEL_FIRST + 1;};
        class ModLabel: GVAR(LcdText) {idc = IDC_LABEL_FIRST + 2;};
        class ChannelLabel: GVAR(LcdText) {idc = IDC_LABEL_FIRST + 3;};
        class KeyLabel: GVAR(LcdText) {idc = IDC_LABEL_FIRST + 4;};
        class Title: GVAR(LcdText) {idc = IDC_TITLE;};
        class Corner: GVAR(LcdText) {idc = IDC_CORNER;};
        class Line1: GVAR(LcdText) {idc = IDC_LINE_FIRST;};
        class Line2: GVAR(LcdText) {idc = IDC_LINE_FIRST + 1;};
        class Line3: GVAR(LcdText) {idc = IDC_LINE_FIRST + 2;};
        class Line4: GVAR(LcdText) {idc = IDC_LINE_FIRST + 3;};
        class Line5: GVAR(LcdText) {idc = IDC_LINE_FIRST + 4;};
        class LineValue1: GVAR(LcdText) {idc = IDC_LINE_VALUE_FIRST;};
        class LineValue2: GVAR(LcdText) {idc = IDC_LINE_VALUE_FIRST + 1;};
        class LineValue3: GVAR(LcdText) {idc = IDC_LINE_VALUE_FIRST + 2;};
        class LineValue4: GVAR(LcdText) {idc = IDC_LINE_VALUE_FIRST + 3;};
        class LineValue5: GVAR(LcdText) {idc = IDC_LINE_VALUE_FIRST + 4;};
        class Entry: GVAR(LcdLarge) {idc = IDC_ENTRY;};
        // Last, so the gaps between the LCD pixels also cross the text.
        class Grid: RscPicture {
            idc = IDC_LCD_GRID;
            text = QPATHTOF(data\lcd_grid_ca.paa);
            LCD_GLASS
        };
    };

    class controls {
        class Key1: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit1);
            onMouseButtonDown = QUOTE([ARR_2('1',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEY1
        };
        class Key2: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit2);
            onMouseButtonDown = QUOTE([ARR_2('2',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEY2
        };
        class Key3: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit3);
            onMouseButtonDown = QUOTE([ARR_2('3',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEY3
        };
        class KeyClear: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyClear);
            onMouseButtonDown = QUOTE([ARR_2('CLR',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEYCLEAR
        };
        class Key4: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit4);
            onMouseButtonDown = QUOTE([ARR_2('4',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEY4
        };
        class Key5: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit5);
            onMouseButtonDown = QUOTE([ARR_2('5',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEY5
        };
        class Key6: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit6);
            onMouseButtonDown = QUOTE([ARR_2('6',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEY6
        };
        class KeyEnter: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyEnter);
            onMouseButtonDown = QUOTE([ARR_2('ENT',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEYENTER
        };
        class Key7: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit7);
            onMouseButtonDown = QUOTE([ARR_2('7',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEY7
        };
        class Key8: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit8);
            onMouseButtonDown = QUOTE([ARR_2('8',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEY8
        };
        class Key9: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit9);
            onMouseButtonDown = QUOTE([ARR_2('9',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEY9
        };
        class KeyNext: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyNext);
            onMouseButtonDown = QUOTE([ARR_2('+',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEYNEXT
        };
        class Key0: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit0);
            onMouseButtonDown = QUOTE([ARR_2('0',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEY0
        };
        class KeyPrevious: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyPrevious);
            onMouseButtonDown = QUOTE([ARR_2('-',_this select 1)] call FUNC(onButtonPress));
            PANEL_KEYPREVIOUS
        };
        class KnobVolume: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(knobVolume);
            onMouseButtonDown = QUOTE([ARR_2('VOL',_this select 1)] call FUNC(onButtonPress));
            PANEL_KNOBVOLUME
        };
        class KnobPreset: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(knobPreset);
            onMouseButtonDown = QUOTE([ARR_2('PRE',_this select 1)] call FUNC(onButtonPress));
            PANEL_KNOBPRESET
        };
        class Focus1: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(focus1);
            onMouseButtonDown = QUOTE([ARR_2('LEFT',_this select 1)] call FUNC(onButtonPress));
            PANEL_FOCUS1
        };
        class Focus2: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(focus2);
            onMouseButtonDown = QUOTE([ARR_2('RIGHT',_this select 1)] call FUNC(onButtonPress));
            PANEL_FOCUS2
        };
    };
};
