class RscText;
class RscButton;

// Screen of the DF-2
class GVAR(bar): RscText {
    text = "";
    shadow = 0;
};
class GVAR(text): RscText {
    style = 2;
    shadow = 0;
    font = "TRE_LCD";
    text = "";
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
    onUnload = QUOTE(GVAR(holdUntil) = -1);
    class controls {};
};

// The same screen on the weapon in the hands. The P3D names this class in its texture, so the name stays
class TRE_sys_beacon_screen {
    idd = -1;
    onLoad = QUOTE(with uiNamespace do {GVAR(screenDisplay) = _this select 0});
    class controlsBackground {};
    class controls {};
};
