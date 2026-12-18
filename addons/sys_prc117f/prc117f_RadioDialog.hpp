class Prc117f_RadioDialog {
    idd = 31337;
    MovingEnable = 0;
    onUnload = QUOTE(['closeGui'] call GUI_INTERACT_EVENT);
    onLoad = QUOTE(_this call FUNC(render));
    controlsBackground[] = {"Prc117fBackground"};
    objects[] = {};

    class Prc117fBackground: Prc117f_RscBackground {
        type = CT_STATIC;
        idc = -1;
        style = QUOTE(ST_PICTURE + ST_KEEP_ASPECT_RATIO);
        colorBackground[] = {0, 0, 0, 0};
        colorText[] = {1, 1, 1, 1};
        font = "PixelSplitterBold";
        sizeEx = 0.03;
        PANEL_RECT(0,0,2048,1024)
        text = QPATHTOF(Data\panel\face.paa);
    };
    class controls {

        BEGIN_CONTROL(DisplayBackground,Prc117f_RscBackground,99990)
            style = 0x800;
            PANEL_RECT(582,304,386,117)
            colorBackground[] = {0.9, 0.96, 0.2, 0};
            text = "";
        END_CONTROL


        class BatteryBar {
            idc = 99991;
            PANEL_RECT(656,311,34,14)
            type = 8;
            style = 0;
            colorFrame[] = {0.2, 0.2, 0.2, 1};
            colorBar[] = {0.2, 0.2, 0.2, 1};
            texture = "#(argb,8,8,3)color(1,1,1,1)";
            tooltip = "ST_HORIZONTAL";
        };

        class VolumeBar {
            idc = 99994;
            PANEL_RECT(656,311,34,14)
            type = 8;
            style = 0;
            colorFrame[] = {0.2, 0.2, 0.2, 1};
            colorBar[] = {0.2, 0.2, 0.2, 1};
            texture = "#(argb,8,8,3)color(1,1,1,1)";
            tooltip = "ST_HORIZONTAL";
        };

        class TransmitBar {
            idc = 99995;
            PANEL_RECT(897,336,49,24)
            type = 8;
            style = 0;
            colorFrame[] = {0.2, 0.2, 0.2, 1};
            colorBar[] = {0.2, 0.2, 0.2, 1};
            texture = "#(argb,8,8,3)color(1,1,1,1)";
            tooltip = "ST_HORIZONTAL";
        };

        class LoadingBar {
            idc = 99992;
            PANEL_RECT(673,376,181,10)
            type = 8;
            style = 0;
            colorFrame[] = {0.2, 0.2, 0.2,1};
            colorBar[] = {0.2, 0.2, 0.2, 1};
            texture = "#(argb,8,8,3)color(1,1,1,1)";
            tooltip = "ST_HORIZONTAL";
        };

        class LogoIcon: Prc117f_RscPicture {
            idc = 99993;
            PANEL_RECT(724,311,102,102)
            text = QPATHTOF(Data\icons\tre_logo.paa);
            colorText[] = {0,0,0,1};
        };

        class TransmitIcon: Prc117f_RscPicture {
            idc = 99902;
            PANEL_RECT(903,308,54,21)
            colorText[] = { 0, 0, 0, 1 };
            text = QPATHTOF(Data\icons\icon_transmit.paa);
        };

        class UpIcon: Prc117f_RscPicture {
            idc = 99903;
            PANEL_RECT(941,352,20,20)
            text = QPATHTOF(Data\icons\icon_up.paa);
            colorText[] = { 0, 0, 0, 1  };
        };

        class DownIcon: Prc117f_RscPicture {
            idc = 99904;
            PANEL_RECT(941,352,20,20)
            text = QPATHTOF(Data\icons\icon_down.paa);
            colorText[] = { 0, 0, 0, 1 };
        };

        class UpDownIcon: Prc117f_RscPicture {
            idc = 99905;
            PANEL_RECT(941,352,20,20)
            text = QPATHTOF(Data\icons\icon_updown.paa);
            colorText[] = { 0, 0, 0, 1 };
        };

        class ScrollbarIcon: Prc117f_RscPicture {
            idc = 99906;
            PANEL_RECT(948,312,13,100)
            text = QPATHTOF(Data\icons\icon_scrollbar.paa);
            colorText[] = { 0, 0, 0, 1 };
        };




        TEXT_ROW_LARGE(21,ROW_LARGE_X,ROW_LARGE_Y,0,ROW_LARGE_W,ROW_LARGE_H,ROW_LARGE_OFFX,ROW_LARGE_OFFY,ROW_LARGE_FONT_SIZE)
        TEXT_ROW_LARGE(22,ROW_LARGE_X,ROW_LARGE_Y,1,ROW_LARGE_W,ROW_LARGE_H,ROW_LARGE_OFFX,ROW_LARGE_OFFY,ROW_LARGE_FONT_SIZE)
        TEXT_ROW_LARGE(23,ROW_LARGE_X,ROW_LARGE_Y,2,ROW_LARGE_W,ROW_LARGE_H,ROW_LARGE_OFFX,ROW_LARGE_OFFY,ROW_LARGE_FONT_SIZE)
        TEXT_ROW_LARGE(24,ROW_LARGE_X,ROW_LARGE_Y,3,ROW_LARGE_W,ROW_LARGE_H,ROW_LARGE_OFFX,ROW_LARGE_OFFY,ROW_LARGE_FONT_SIZE)

        TEXT_ROW_XLARGE(31,ROW_XLARGE_X,ROW_XLARGE_Y,0,ROW_XLARGE_W,ROW_XLARGE_H,ROW_XLARGE_OFFX,ROW_XLARGE_OFFY,ROW_XLARGE_FONT_SIZE)
        TEXT_ROW_XLARGE(32,ROW_XLARGE_X,ROW_XLARGE_Y,1,ROW_XLARGE_W,ROW_XLARGE_H,ROW_XLARGE_OFFX,ROW_XLARGE_OFFY,ROW_XLARGE_FONT_SIZE)

        TEXT_ROW_XXLARGE(41,ROW_XXLARGE_X,ROW_XXLARGE_Y,0,ROW_XXLARGE_W,ROW_XXLARGE_H,ROW_XXLARGE_OFFX,ROW_XXLARGE_OFFY,ROW_XXLARGE_FONT_SIZE)

        TEXT_ROW_SMALL(11,ROW_SMALL_X,ROW_SMALL_Y,0,ROW_SMALL_W,ROW_SMALL_H,ROW_SMALL_OFFX,ROW_SMALL_OFFY,ROW_SMALL_FONT_SIZE)
        TEXT_ROW_SMALL(12,ROW_SMALL_X,ROW_SMALL_Y,1,ROW_SMALL_W,ROW_SMALL_H,ROW_SMALL_OFFX,ROW_SMALL_OFFY,ROW_SMALL_FONT_SIZE)
        TEXT_ROW_SMALL(13,ROW_SMALL_X,ROW_SMALL_Y,2,ROW_SMALL_W,ROW_SMALL_H,ROW_SMALL_OFFX,ROW_SMALL_OFFY,ROW_SMALL_FONT_SIZE)
        TEXT_ROW_SMALL(14,ROW_SMALL_X,ROW_SMALL_Y,3,ROW_SMALL_W,ROW_SMALL_H,ROW_SMALL_OFFX,ROW_SMALL_OFFY,ROW_SMALL_FONT_SIZE)
        TEXT_ROW_SMALL(15,ROW_SMALL_X,ROW_SMALL_Y,4,ROW_SMALL_W,ROW_SMALL_H,ROW_SMALL_OFFX,ROW_SMALL_OFFY,ROW_SMALL_FONT_SIZE)

        BEGIN_CONTROL(MODE_ICON,Prc117f_RscPicture,99901)
            PANEL_RECT(1109,562,128,128)
            colorText[] = {1,1,1,1};
            text = QPATHTOF(Data\panel\mode1.paa);
        END_CONTROL

        BEGIN_CONTROL(MODE_KNOB,Prc117f_RscButton,99902+222)
            PANEL_RECT(1109,562,128,128)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['MODE_KNOB'] + _this) call FUNC(onButtonPress));
        END_CONTROL



        BEGIN_CONTROL(BUTTON_ICON,Prc117f_RscPicture,1000)
            PANEL_RECT(0,0,64,64)
            colorText[] = {1,1,1,1};
            text = "";
        END_CONTROL

        BEGIN_CONTROL(BUTTON_ZERO,Prc117f_RscButton,99902+100)
            KEY_RECT(580,526)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['0'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_ONE,Prc117f_RscButton,99902+101)
            KEY_RECT(658,526)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['1'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_TWO,Prc117f_RscButton,99902+102)
            KEY_RECT(736,526)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['2'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_THREE,Prc117f_RscButton,99902+103)
            KEY_RECT(814,526)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['3'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_FOUR,Prc117f_RscButton,99902+104)
            KEY_RECT(658,603)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['4'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_FIVE,Prc117f_RscButton,99902+105)
            KEY_RECT(736,603)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['5'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_SIX,Prc117f_RscButton,99902+106)
            KEY_RECT(814,603)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['6'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_SEVEN,Prc117f_RscButton,99902+107)
            KEY_RECT(658,680)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['7'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_EIGHT,Prc117f_RscButton,99902+108)
            KEY_RECT(736,680)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['8'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_NINE,Prc117f_RscButton,99902+109)
            KEY_RECT(814,680)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['9'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_VOLUME_UP,Prc117f_RscButton,99902+110)
            KEY_RECT(580,602)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['VOLUME_UP'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_VOLUME_DOWN,Prc117f_RscButton,99902+111)
            KEY_RECT(580,682)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['VOLUME_DOWN'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_LEFT,Prc117f_RscButton,99902+112)
            KEY_RECT(892,526)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['LEFT'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_RIGHT,Prc117f_RscButton,99902+113)
            KEY_RECT(971,526)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['RIGHT'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_CLR,Prc117f_RscButton,99902+114)
            KEY_RECT(892,603)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['CLR'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_ENT,Prc117f_RscButton,99902+115)
            KEY_RECT(892,680)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['ENT'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_PRE_UP,Prc117f_RscButton,99902+116)
            KEY_RECT(971,602)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['PRE_UP'] + _this) call FUNC(onButtonPress));
        END_CONTROL

        BEGIN_CONTROL(BUTTON_PRE_DOWN,Prc117f_RscButton,99902+117)
            KEY_RECT(971,682)
            text = "";
            color[] = {1,1,1,0};
            colorBackground[] = {1,1,1,0};
            onMouseButtonUp = QUOTE((['PRE_DOWN'] + _this) call FUNC(onButtonPress));
        END_CONTROL

    };
};
