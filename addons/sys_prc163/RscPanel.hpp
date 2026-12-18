// AN/PRC-163 panel: the rendered face (data\panel.paa) with the display rows and the clickable regions on top.
// Positions are in units of the screen height from the screen centre, so the panel keeps its shape on any screen.
#define POS_X(value) QUOTE(0.5 + (value) * safeZoneH)
#define POS_Y(value) QUOTE(0.5 + (value) * safeZoneH)
#define SIZE(value) QUOTE((value) * safeZoneH)

class RscPicture;
class RscText;
class RscButton;

class GVAR(LcdRow): RscText {
    style = 2; // centred
    shadow = 0;
    font = "EtelkaMonospacePro";
    colorText[] = {0.056, 0.077, 0.046, 1};
    text = "";
};

class GVAR(Hit): RscButton {
    text = "";
    shadow = 0;
    borderSize = 0;
    colorBackground[] = {0, 0, 0, 0};
    colorBackgroundActive[] = {1, 1, 1, 0.07};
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
            x = POS_X(-0.36);
            y = POS_Y(-0.48);
            w = SIZE(0.72);
            h = SIZE(0.96);
        };
        class Backlight: RscPicture {
            idc = IDC_LCD_BACKLIGHT;
            text = QPATHTOF(data\lcd_ca.paa);
            x = POS_X(-0.0998182);
            y = POS_Y(0.0262731);
            w = SIZE(0.1996364);
            h = SIZE(0.1450473);
        };
        class Row0: GVAR(LcdRow) {
            idc = 10; // IDC_ROW_FIRST + 0
            sizeEx = SIZE(0.01400);
            x = POS_X(-0.0942034);
            y = POS_Y(0.0279465);
            w = SIZE(0.1534705);
            h = SIZE(0.0147840);
        };
        class Row1: GVAR(LcdRow) {
            idc = 11; // IDC_ROW_FIRST + 1
            sizeEx = SIZE(0.01400);
            x = POS_X(-0.0917080);
            y = POS_Y(0.0649638);
            w = SIZE(0.1834159);
            h = SIZE(0.0147840);
        };
        class Row2: GVAR(LcdRow) {
            idc = 12; // IDC_ROW_FIRST + 2
            sizeEx = SIZE(0.02100);
            x = POS_X(-0.0917080);
            y = POS_Y(0.0801542);
            w = SIZE(0.1834159);
            h = SIZE(0.0221760);
        };
        class Row3: GVAR(LcdRow) {
            idc = 13; // IDC_ROW_FIRST + 3
            sizeEx = SIZE(0.01400);
            x = POS_X(-0.0917080);
            y = POS_Y(0.1042474);
            w = SIZE(0.1834159);
            h = SIZE(0.0147840);
        };
        class Row4: GVAR(LcdRow) {
            idc = 14; // IDC_ROW_FIRST + 4
            sizeEx = SIZE(0.01370);
            x = POS_X(-0.0530284);
            y = POS_Y(0.1384013);
            w = SIZE(0.1434886);
            h = SIZE(0.0144672);
        };
        class Row5: GVAR(LcdRow) {
            idc = 15; // IDC_ROW_FIRST + 5
            sizeEx = SIZE(0.01370);
            x = POS_X(-0.0530284);
            y = POS_Y(0.1535104);
            w = SIZE(0.1434886);
            h = SIZE(0.0144672);
        };
    };

    class controls {
        class Key1: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit1);
            onMouseButtonDown = QUOTE([ARR_2('1',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0908387);
            y = POS_Y(0.2074658);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class Key2: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit2);
            onMouseButtonDown = QUOTE([ARR_2('2',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0452250);
            y = POS_Y(0.2074658);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class Key3: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit3);
            onMouseButtonDown = QUOTE([ARR_2('3',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0003886);
            y = POS_Y(0.2074658);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class KeyClear: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyClear);
            onMouseButtonDown = QUOTE([ARR_2('CLR',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0460023);
            y = POS_Y(0.2074658);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class Key4: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit4);
            onMouseButtonDown = QUOTE([ARR_2('4',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0908387);
            y = POS_Y(0.2554523);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class Key5: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit5);
            onMouseButtonDown = QUOTE([ARR_2('5',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0452250);
            y = POS_Y(0.2554523);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class Key6: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit6);
            onMouseButtonDown = QUOTE([ARR_2('6',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0003886);
            y = POS_Y(0.2554523);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class KeyEnter: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyEnter);
            onMouseButtonDown = QUOTE([ARR_2('ENT',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0460023);
            y = POS_Y(0.2554523);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class Key7: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit7);
            onMouseButtonDown = QUOTE([ARR_2('7',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0908387);
            y = POS_Y(0.3034389);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class Key8: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit8);
            onMouseButtonDown = QUOTE([ARR_2('8',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0452250);
            y = POS_Y(0.3034389);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class Key9: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit9);
            onMouseButtonDown = QUOTE([ARR_2('9',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0003886);
            y = POS_Y(0.3034389);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class KeyNext: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyNext);
            onMouseButtonDown = QUOTE([ARR_2('+',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0460023);
            y = POS_Y(0.3034389);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class Key0: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyDigit0);
            onMouseButtonDown = QUOTE([ARR_2('0',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0908387);
            y = POS_Y(0.3514254);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class KeyPrevious: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(keyPrevious);
            onMouseButtonDown = QUOTE([ARR_2('-',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0460023);
            y = POS_Y(0.3514254);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class KnobVolume: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(knobVolume);
            onMouseButtonDown = QUOTE([ARR_2('VOL',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.1472727);
            y = POS_Y(-0.3484623);
            w = SIZE(0.0818182);
            h = SIZE(0.0733091);
        };
        class KnobPreset: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(knobPreset);
            onMouseButtonDown = QUOTE([ARR_2('PRE',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0654545);
            y = POS_Y(-0.3484623);
            w = SIZE(0.0818182);
            h = SIZE(0.0733091);
        };
        class Display: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(display);
            onMouseButtonDown = QUOTE([ARR_2('LCD',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0998182);
            y = POS_Y(0.0262731);
            w = SIZE(0.1996364);
            h = SIZE(0.1450473);
        };
        class Focus1: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(focus1);
            onMouseButtonDown = QUOTE([ARR_2('LEFT',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(-0.0452250);
            y = POS_Y(0.3514254);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
        class Focus2: GVAR(Hit) {
            idc = -1;
            tooltip = CSTRING(focus2);
            onMouseButtonDown = QUOTE([ARR_2('RIGHT',_this select 1)] call FUNC(onButtonPress));
            x = POS_X(0.0003886);
            y = POS_Y(0.3514254);
            w = SIZE(0.0448364);
            h = SIZE(0.0471273);
        };
    };
};
