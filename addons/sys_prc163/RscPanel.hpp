#include "gui\panelLayout.hpp"

class RscPicture;
class RscText;
class RscButton;

class GVAR(LcdRow): RscText {
    style = 0; // left, fixed columns (see panelLayout.hpp)
    // Dark grey, slightly see-through pixels with a faint drop shadow: on a real LCD the pixels sit above the reflector.
    shadow = 1;
    colorShadow[] = {0, 0, 0, 0.22};
    font = "TRE_LCD";
    colorText[] = {0.07, 0.08, 0.075, 0.9};
    text = "";
};

class GVAR(LcdPicture): RscPicture {
    colorText[] = {0.07, 0.08, 0.075, 0.9};
    text = "";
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
            text = QPATHTOF(data\panel.paa);
            colorText[] = {0.83, 0.83, 0.80, 1};
            PANEL_FACE
        };
        // The glass uses a 160 by 96 grid. Keep the unpowered tint under the live overlay.
        class Glass: RscText {
            idc = -1;
            text = "";
            colorBackground[] = {0.14, 0.16, 0.09, 0.72};
            LCD_GLASS
        };
        class Backlight: RscPicture {
            idc = IDC_LCD_BACKLIGHT;
            text = QPATHTOF(data\lcd_ca.paa);
            LCD_GLASS
        };
        class HatchOne: GVAR(LcdPicture) {
            idc = IDC_HATCH_FIRST;
            text = QPATHTOF(data\hatch_ca.paa);
            LCD_HATCHONE
        };
        class HatchTwo: HatchOne {
            idc = IDC_HATCH_FIRST + 1;
            LCD_HATCHTWO
        };
        class HatchModule: HatchOne {
            idc = IDC_HATCH_FIRST + 2;
            LCD_HATCHMODULE
        };
        LCD_CLOCK
        LCD_CROSSBAND
        LCD_TABONE
        LCD_TABTWO
        LCD_TABONE_CRYPTO
        LCD_TABTWO_CRYPTO
        LCD_MODULE
        LCD_EAR
        LCD_WAVEFORM
        LCD_CHANNEL
        // Picture: render sets dir_tx_ca / dir_rx_ca, or no texture when the receiver is idle.
        class Direction: GVAR(LcdPicture) {
            idc = IDC_DIRECTION;
            LCD_DIRECTION
        };
        LCD_TYPEVALUE
        LCD_TRAFFICVALUE
        LCD_MODVALUE
        LCD_CHANNELVALUE
        LCD_KEYVALUE
        LCD_TYPELABEL
        LCD_TRAFFICLABEL
        LCD_MODLABEL
        LCD_CHANNELLABEL
        LCD_KEYLABEL
        LCD_SOFTLEFT
        LCD_MESSAGE
        LCD_SOFTRIGHT
        LCD_BANNER
        LCD_LINE1
        LCD_LINE2
        LCD_LINE3
        LCD_LINE4
        LCD_LINE5
        class VolumeFrame: GVAR(LcdRow) {
            idc = IDC_VOLUME_FRAME;
            style = 64; // ST_FRAME
            LCD_VOLUME_FRAME
        };
        class MeterFrame: VolumeFrame {
            idc = IDC_METER_FRAME;
            LCD_METER_FRAME
        };
        class Volume: GVAR(LcdRow) {
            idc = IDC_LCD_VOLUME;
            colorBackground[] = {0.07, 0.08, 0.075, 0.9};
            LCD_VOLUME
        };
        class Meter: Volume {
            idc = IDC_LCD_METER;
            LCD_METER
        };
        // Last, so the gaps between the LCD pixels also cross the text.
        class Grid: RscPicture {
            idc = IDC_LCD_GRID;
            text = QPATHTOF(data\lcd_grid_ca.paa);
            LCD_GRID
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
