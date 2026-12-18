// AN/PRC-163 panel: the rendered face (data\panel.paa) with the display rows and the clickable regions on top.
// Positions are in units of the screen height from the screen centre, so the panel keeps its shape on any screen.
#define POS_X(value) QUOTE(0.5 + (value) * 0.9 * safeZoneH)
#define POS_Y(value) QUOTE(0.5 + (value) * 1.05 * safeZoneH)
#define SIZE(value) QUOTE((value) * safeZoneH)

#define PANEL_W(value) SIZE((value) * 0.9)
#define PANEL_H(value) SIZE((value) * 1.05)
#define LCD_RECT(px,py,pw,ph) \
    x = POS_X(-0.0998182 + (px) * 0.1996364 / 160); \
    y = POS_Y(0.0262731 + (py) * 0.1450473 / 96); \
    w = PANEL_W((pw) * 0.1996364 / 160); \
    h = PANEL_H((ph) * 0.1450473 / 96);

class RscPicture;
class RscText;
class RscButton;

class GVAR(LcdRow): RscText {
    style = 2; // centred
    shadow = 0;
    font = "PixelSplitterBold";
    colorText[] = {0.018, 0.024, 0.008, 1};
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
            x = POS_X(-0.36);
            y = POS_Y(-0.48);
            w = PANEL_W(0.72);
            h = PANEL_H(0.96);
        };
        // The glass uses a 160 by 96 grid. Keep the unpowered tint under the live overlay.
        class Glass: RscText {
            idc = -1;
            text = "";
            colorBackground[] = {0.14, 0.16, 0.09, 0.72};
            LCD_RECT(0,0,160,96)
        };
        class Backlight: RscPicture {
            idc = IDC_LCD_BACKLIGHT;
            text = QPATHTOF(data\lcd_ca.paa);
            LCD_RECT(0,0,160,96)
        };
        class Clock: GVAR(LcdRow) {
            idc = 10;
            sizeEx = SIZE(0.013);
            LCD_RECT(38,1,80,12)
        };
        class Ear: GVAR(LcdRow) {
            idc = 11;
            sizeEx = SIZE(0.013);
            LCD_RECT(6,24,13,12)
        };
        class Channel: GVAR(LcdRow) {
            idc = 12;
            style = 0;
            sizeEx = SIZE(0.0135);
            LCD_RECT(6,35,119,15)
        };
        class Mode: GVAR(LcdRow) {
            idc = 13;
            sizeEx = SIZE(0.013);
            LCD_RECT(6,49,148,13)
        };
        class Secondary: GVAR(LcdRow) {
            idc = 14;
            sizeEx = SIZE(0.011);
            LCD_RECT(22,70,116,12)
        };
        class Entry: GVAR(LcdRow) {
            idc = 15;
            sizeEx = SIZE(0.011);
            LCD_RECT(22,81,116,12)
        };
        class Frequency: GVAR(LcdRow) {
            idc = 16;
            sizeEx = SIZE(0.012);
            LCD_RECT(63,24,90,12)
        };
        class Status: GVAR(LcdRow) {
            idc = 17;
            sizeEx = SIZE(0.010);
            LCD_RECT(123,36,30,13)
        };
        class Security: GVAR(LcdRow) {
            idc = 18;
            sizeEx = SIZE(0.012);
            LCD_RECT(35,13,21,11)
        };
        class OtherSecurity: Security {
            idc = 19;
            LCD_RECT(98,13,20,11)
        };
        class Focus: Security {
            idc = 20;
            LCD_RECT(120,13,25,11)
        };
        class OtherReceiver: Security {
            idc = 21;
            LCD_RECT(1,74,20,13)
        };
        class Volume: RscText {
            idc = IDC_LCD_VOLUME;
            text = "";
            colorBackground[] = {0.018, 0.024, 0.008, 1};
            LCD_RECT(39,27,22,6)
        };
    };

    class controls {
        class Key1: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit1);
            onMouseButtonDown = QUOTE([ARR_2('1',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0871875);
            y = POS_Y(0.2100000);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class Key2: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit2);
            onMouseButtonDown = QUOTE([ARR_2('2',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0414844);
            y = POS_Y(0.2100000);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class Key3: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit3);
            onMouseButtonDown = QUOTE([ARR_2('3',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0042187);
            y = POS_Y(0.2100000);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class KeyClear: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyClear);
            onMouseButtonDown = QUOTE([ARR_2('CLR',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0492187);
            y = POS_Y(0.2100000);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class Key4: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit4);
            onMouseButtonDown = QUOTE([ARR_2('4',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0871875);
            y = POS_Y(0.2587500);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class Key5: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit5);
            onMouseButtonDown = QUOTE([ARR_2('5',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0414844);
            y = POS_Y(0.2587500);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class Key6: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit6);
            onMouseButtonDown = QUOTE([ARR_2('6',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0042187);
            y = POS_Y(0.2587500);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class KeyEnter: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyEnter);
            onMouseButtonDown = QUOTE([ARR_2('ENT',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0492187);
            y = POS_Y(0.2587500);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class Key7: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit7);
            onMouseButtonDown = QUOTE([ARR_2('7',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0871875);
            y = POS_Y(0.3065625);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class Key8: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit8);
            onMouseButtonDown = QUOTE([ARR_2('8',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0414844);
            y = POS_Y(0.3065625);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class Key9: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit9);
            onMouseButtonDown = QUOTE([ARR_2('9',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0042187);
            y = POS_Y(0.3065625);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class KeyNext: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyNext);
            onMouseButtonDown = QUOTE([ARR_2('+',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0492187);
            y = POS_Y(0.3065625);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0431250);
        };
        class Key0: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit0);
            onMouseButtonDown = QUOTE([ARR_2('0',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0871875);
            y = POS_Y(0.3543750);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class KeyPrevious: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyPrevious);
            onMouseButtonDown = QUOTE([ARR_2('-',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0492187);
            y = POS_Y(0.3496875);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0431250);
        };
        class KnobVolume: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(knobVolume);
            onMouseButtonDown = QUOTE([ARR_2('VOL',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.1472727);
            y = POS_Y(-0.3484623);
            w = PANEL_W(0.0818182);
            h = PANEL_H(0.0733091);
        };
        class KnobPreset: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(knobPreset);
            onMouseButtonDown = QUOTE([ARR_2('PRE',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0654545);
            y = POS_Y(-0.3484623);
            w = PANEL_W(0.0818182);
            h = PANEL_H(0.0733091);
        };
        class Display: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(display);
            onMouseButtonDown = QUOTE([ARR_2('LCD',_this select 1)] call FUNC(onButtonPress));
            LCD_RECT(0,0,160,96)
        };
        class Focus1: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(focus1);
            onMouseButtonDown = QUOTE([ARR_2('LEFT',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0414844);
            y = POS_Y(0.3543750);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
        class Focus2: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(focus2);
            onMouseButtonDown = QUOTE([ARR_2('RIGHT',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0042187);
            y = POS_Y(0.3543750);
            w = PANEL_W(0.0370000);
            h = PANEL_H(0.0390000);
        };
    };
};
