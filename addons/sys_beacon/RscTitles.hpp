class RscText;
class RscButton;

class GVAR(readout): RscText {
    shadow = 0;
    style = 2;
    font = "PixelSplitterBold";
    text = "";
    colorText[] = {0.05,0.10,0.075,1};
    colorBackground[] = {0,0,0,0};
};

class GVAR(key): RscButton {
    text = "";
    shadow = 0;
    borderSize = 0;
    colorBackground[] = {0,0,0,0};
    colorBackgroundActive[] = {1,0.85,0.55,0.13};
    colorBackgroundDisabled[] = {0,0,0,0};
    colorFocused[] = {0,0,0,0};
    colorShadow[] = {0,0,0,0};
    colorBorder[] = {0,0,0,0};
    soundEnter[] = {"",0,1};
    soundPush[] = {"",0,1};
    soundClick[] = {"",0,1};
    soundEscape[] = {"",0,1};
};

class GVAR(panel) {
    idd = PANEL_ID;
    movingEnable = 0;
    onUnload = QUOTE(GVAR(armedUntil) = -1);
    class controls {};
};

class RscTitles {
    class GVAR(meter) {
        idd = -1;
        duration = 1e7;
        fadeIn = 0;
        fadeOut = 0;
        onLoad = QUOTE(with uiNamespace do {GVAR(display) = _this select 0});
        onUnload = QUOTE(with uiNamespace do {GVAR(display) = displayNull});
        class controls {};
    };
};
