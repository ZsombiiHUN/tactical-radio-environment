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

#define PANEL_BOX(px,py,pw,ph) x = POS_X(px); y = POS_Y(py); w = PANEL_W(pw); h = PANEL_H(ph);

#define PANEL_FACE PANEL_BOX(-0.36,-0.48,0.72,0.96)
#define PANEL_KEY1 PANEL_BOX(-0.0871875,0.2100000,0.0370000,0.0390000)
#define PANEL_KEY2 PANEL_BOX(-0.0414844,0.2100000,0.0370000,0.0390000)
#define PANEL_KEY3 PANEL_BOX(0.0042187,0.2100000,0.0370000,0.0390000)
#define PANEL_KEYCLEAR PANEL_BOX(0.0492187,0.2100000,0.0370000,0.0390000)
#define PANEL_KEY4 PANEL_BOX(-0.0871875,0.2587500,0.0370000,0.0390000)
#define PANEL_KEY5 PANEL_BOX(-0.0414844,0.2587500,0.0370000,0.0390000)
#define PANEL_KEY6 PANEL_BOX(0.0042187,0.2587500,0.0370000,0.0390000)
#define PANEL_KEYENTER PANEL_BOX(0.0492187,0.2587500,0.0370000,0.0390000)
#define PANEL_KEY7 PANEL_BOX(-0.0871875,0.3065625,0.0370000,0.0390000)
#define PANEL_KEY8 PANEL_BOX(-0.0414844,0.3065625,0.0370000,0.0390000)
#define PANEL_KEY9 PANEL_BOX(0.0042187,0.3065625,0.0370000,0.0390000)
#define PANEL_KEYNEXT PANEL_BOX(0.0492187,0.3065625,0.0370000,0.0431250)
#define PANEL_KEY0 PANEL_BOX(-0.0871875,0.3543750,0.0370000,0.0390000)
#define PANEL_KEYPREVIOUS PANEL_BOX(0.0492187,0.3496875,0.0370000,0.0431250)
#define PANEL_KNOBVOLUME PANEL_BOX(-0.1472727,-0.3484623,0.0818182,0.0733091)
#define PANEL_KNOBPRESET PANEL_BOX(0.0654545,-0.3484623,0.0818182,0.0733091)
#define PANEL_FOCUS1 PANEL_BOX(-0.0414844,0.3543750,0.0370000,0.0390000)
#define PANEL_FOCUS2 PANEL_BOX(0.0042187,0.3543750,0.0370000,0.0390000)

#define LCD_GLASS LCD_RECT(0,0,160,96)
#define LCD_VOLUME LCD_RECT(36,28,23,5)
#define LCD_METER LCD_RECT(128,40,26,7)
// Text uses the TRE_LCD fonts (sys_fonts, Terminus) in two sizes, like the real display: small bold for status and labels,
// large thin for the preset row and the TYPE/TRF/MOD/CHAN/KEY values. TRE_LCD has a pixel font for every height from 6 to 32,
// so Arma picks one that matches the screen size instead of scaling a bitmap. Text is left-aligned in fixed columns;
// only the clock, softkeys and message box are centred.
#define LCD_SMALL 0.012
#define LCD_LARGE 0.017
#define LCD_LINE(label,num,px,py,pw,ph,fontSize) \
    class label: GVAR(LcdRow) { \
        idc = num; \
        sizeEx = SIZE(fontSize); \
        LCD_RECT(px,py,pw,ph) \
    };
#define LCD_LINE_CENTRED(label,num,px,py,pw,ph,fontSize) \
    class label: GVAR(LcdRow) { \
        idc = num; \
        style = 2; \
        sizeEx = SIZE(fontSize); \
        LCD_RECT(px,py,pw,ph) \
    };
// The large text is thin on the real display, so it uses the regular-weight TRE_LCD_Thin.
#define LCD_LINE_THIN(label,num,px,py,pw,ph,fontSize) \
    class label: GVAR(LcdRow) { \
        idc = num; \
        font = "TRE_LCD_Thin"; \
        sizeEx = SIZE(fontSize); \
        LCD_RECT(px,py,pw,ph) \
    };
#define LCD_CLOCK LCD_LINE_CENTRED(Clock,IDC_CLOCK,42,1,76,10,LCD_SMALL)
#define LCD_CROSSBAND LCD_LINE(Crossband,IDC_CROSSBAND,3,1,40,10,LCD_SMALL)
#define LCD_TABONE LCD_LINE(TabOne,IDC_TAB_FIRST,4,12,59,12,LCD_SMALL)
#define LCD_TABTWO LCD_LINE(TabTwo,IDC_TAB_FIRST + 1,64,12,59,12,LCD_SMALL)
#define LCD_MODULE LCD_LINE(Module,IDC_MODULE,124,12,32,12,LCD_SMALL)
#define LCD_EAR LCD_LINE(Ear,IDC_EAR,3,25,32,11,LCD_SMALL)
#define LCD_WAVEFORM LCD_LINE(Waveform,IDC_WAVEFORM,61,25,95,11,LCD_SMALL)
#define LCD_CHANNEL LCD_LINE_THIN(Channel,IDC_CHANNEL,3,36,114,15,LCD_LARGE)
#define LCD_DIRECTION LCD_RECT(116,38,11,11)
#define LCD_TYPEVALUE LCD_LINE_THIN(TypeValue,IDC_VALUE_FIRST,3,51,31,13,LCD_LARGE)
#define LCD_TRAFFICVALUE LCD_LINE_THIN(TrafficValue,IDC_VALUE_FIRST + 1,34,51,31,13,LCD_LARGE)
#define LCD_MODVALUE LCD_LINE_THIN(ModValue,IDC_VALUE_FIRST + 2,65,51,31,13,LCD_LARGE)
#define LCD_CHANNELVALUE LCD_LINE_THIN(ChannelValue,IDC_VALUE_FIRST + 3,96,51,31,13,LCD_LARGE)
#define LCD_KEYVALUE LCD_LINE_THIN(KeyValue,IDC_VALUE_FIRST + 4,127,51,29,13,LCD_LARGE)
#define LCD_TYPELABEL LCD_LINE(TypeLabel,IDC_LABEL_FIRST,3,64,31,10,LCD_SMALL)
#define LCD_TRAFFICLABEL LCD_LINE(TrafficLabel,IDC_LABEL_FIRST + 1,34,64,31,10,LCD_SMALL)
#define LCD_MODLABEL LCD_LINE(ModLabel,IDC_LABEL_FIRST + 2,65,64,31,10,LCD_SMALL)
#define LCD_CHANNELLABEL LCD_LINE(ChannelLabel,IDC_LABEL_FIRST + 3,96,64,31,10,LCD_SMALL)
#define LCD_KEYLABEL LCD_LINE(KeyLabel,IDC_LABEL_FIRST + 4,127,64,29,10,LCD_SMALL)
#define LCD_SOFTLEFT LCD_LINE_CENTRED(SoftLeft,IDC_SOFT_LEFT,0,79,36,12,LCD_SMALL)
// The message row: LCD_MESSAGE_Y and LCD_MESSAGE_Y_BANNER are in script_component.hpp, render moves it.
#define LCD_MESSAGE LCD_LINE_CENTRED(Message,IDC_MESSAGE,35,LCD_MESSAGE_Y,90,10,LCD_SMALL)
#define LCD_SOFTRIGHT LCD_LINE_CENTRED(SoftRight,IDC_SOFT_RIGHT,124,79,36,12,LCD_SMALL)
#define LCD_BANNER LCD_LINE_CENTRED(Banner,IDC_BANNER,35,85,90,10,LCD_SMALL)
#define LCD_LINE1 LCD_LINE(Line1,IDC_LINE_FIRST,3,12,154,12,LCD_SMALL)
#define LCD_LINE2 LCD_LINE(Line2,IDC_LINE_FIRST + 1,3,24,154,12,LCD_SMALL)
#define LCD_LINE3 LCD_LINE(Line3,IDC_LINE_FIRST + 2,3,36,154,12,LCD_SMALL)
#define LCD_LINE4 LCD_LINE(Line4,IDC_LINE_FIRST + 3,3,48,154,12,LCD_SMALL)
#define LCD_LINE5 LCD_LINE(Line5,IDC_LINE_FIRST + 4,3,60,154,12,LCD_SMALL)
#define LCD_VOLUME_FRAME LCD_RECT(35,27,25,7)
#define LCD_METER_FRAME LCD_RECT(127,39,28,9)
// PT/CT at the right end of each tab, right-aligned. The hatch box sits in the gap between VULOS and PT/CT, which is
// wider than either text needs at any font size Arma picks, so it never overlaps the letters.
#define LCD_LINE_RIGHT(label,num,px,py,pw,ph,fontSize) \
    class label: GVAR(LcdRow) { \
        idc = num; \
        style = 1; \
        sizeEx = SIZE(fontSize); \
        LCD_RECT(px,py,pw,ph) \
    };
#define LCD_TABONE_CRYPTO LCD_LINE_RIGHT(TabOneCrypto,IDC_TAB_CRYPTO_FIRST,4,12,59,12,LCD_SMALL)
#define LCD_TABTWO_CRYPTO LCD_LINE_RIGHT(TabTwoCrypto,IDC_TAB_CRYPTO_FIRST + 1,64,12,59,12,LCD_SMALL)
// Pixel grid over the whole glass, and the hatch boxes of the tabs not in focus (between VULOS and PT, after MM).
#define LCD_GRID LCD_GLASS
#define LCD_HATCHONE LCD_RECT(36,14,13,8)
#define LCD_HATCHTWO LCD_RECT(96,14,13,8)
#define LCD_HATCHMODULE LCD_RECT(139,14,15,8)
