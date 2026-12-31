// The TRE keys as native Arma 3 actions, so they can also be bound to joystick and HOTAS buttons under Controls.
// Each one runs the code of the CBA keybind with the given name, see fnc_handleUserAction. A new CBA keybind needs an
// entry here too. Players' bindings are saved under the class names: do not rename them.
#define USER_ACTION_CODE(ARGUMENTS) QUOTE([ARGUMENTS] call (missionNamespace getVariable [ARR_2('FUNC(handleUserAction)',{})]))
#define USER_ACTION(KEY) \
        onActivate = USER_ACTION_CODE(ARR_2('KEY',true)); \
        onDeactivate = USER_ACTION_CODE(ARR_2('KEY',false))
// CATEGORY: string key of the part after "TRE" in the name of the CBA addon, for keybinds that are not under "TRE"
#define USER_ACTION_CATEGORY(KEY,CATEGORY) \
        onActivate = USER_ACTION_CODE(ARR_3('KEY',true,'CATEGORY')); \
        onDeactivate = USER_ACTION_CODE(ARR_3('KEY',false,'CATEGORY'))

class CfgUserActions {
    class GVARMAIN(DefaultPTTKey) {
        displayName = CSTRING(DefaultPTTKey);
        tooltip = CSTRING(DefaultPTTKey_description);
        USER_ACTION(DefaultPTTKey);
    };
    class GVARMAIN(AltPTTKey1) {
        displayName = CSTRING(AltPTTKey1);
        tooltip = CSTRING(AltPTTKey1_description);
        USER_ACTION(AltPTTKey1);
    };
    class GVARMAIN(AltPTTKey2) {
        displayName = CSTRING(AltPTTKey2);
        tooltip = CSTRING(AltPTTKey2_description);
        USER_ACTION(AltPTTKey2);
    };
    class GVARMAIN(AltPTTKey3) {
        displayName = CSTRING(AltPTTKey3);
        tooltip = CSTRING(AltPTTKey3_description);
        USER_ACTION(AltPTTKey3);
    };
    class GVARMAIN(ReceiverPTTKey1) {
        displayName = CSTRING(ReceiverPTTKey1);
        tooltip = CSTRING(ReceiverPTTKey1_description);
        USER_ACTION(ReceiverPTTKey1);
    };
    class GVARMAIN(ReceiverPTTKey2) {
        displayName = CSTRING(ReceiverPTTKey2);
        tooltip = CSTRING(ReceiverPTTKey2_description);
        USER_ACTION(ReceiverPTTKey2);
    };
    class GVARMAIN(QuickSwitch) {
        displayName = CSTRING(quickSwitch);
        tooltip = CSTRING(quickHelp);
        USER_ACTION(QuickSwitch);
    };
    class GVARMAIN(CycleRadio) {
        displayName = ECSTRING(sys_list,CycleRadio);
        tooltip = "";
        USER_ACTION(CycleRadio);
    };
    class GVARMAIN(OpenRadio) {
        displayName = ECSTRING(sys_list,OpenRadio);
        tooltip = "";
        USER_ACTION(OpenRadio);
    };
    class GVARMAIN(PreviousChannel) {
        displayName = CSTRING(PreviousChannel);
        tooltip = "";
        USER_ACTION(PreviousChannel);
    };
    class GVARMAIN(NextChannel) {
        displayName = CSTRING(NextChannel);
        tooltip = "";
        USER_ACTION(NextChannel);
    };
    class GVARMAIN(RadioLeftEar) {
        displayName = CSTRING(RadioLeftEar);
        tooltip = "";
        USER_ACTION(RadioLeftEar);
    };
    class GVARMAIN(RadioBothEars) {
        displayName = CSTRING(RadioBothEars);
        tooltip = "";
        USER_ACTION(RadioCentertEar);
    };
    class GVARMAIN(RadioRightEar) {
        displayName = CSTRING(RightRightEar);
        tooltip = "";
        USER_ACTION(RightRightEar);
    };
    class GVARMAIN(Headset) {
        displayName = CSTRING(HeadSet);
        tooltip = "";
        USER_ACTION(HeadSet);
    };
    class GVARMAIN(AntennaDirToggle) {
        displayName = CSTRING(AntennaDirToggle);
        tooltip = "";
        USER_ACTION(acre_AntennaDirToggle);
    };
    class GVARMAIN(BabelCycle) {
        displayName = CSTRING(BabelCycleKey);
        tooltip = "";
        USER_ACTION(BabelCycleKey);
    };
    class GVARMAIN(VolumeControl) {
        displayName = ECSTRING(sys_gui,VolumeControl);
        tooltip = "";
        USER_ACTION(VolumeControl);
    };
    class GVARMAIN(CycleVoice) {
        displayName = ECSTRING(sys_gui,CycleVoiceLevel);
        tooltip = "";
        USER_ACTION(CycleVoice);
    };
    class GVARMAIN(IntercomPTTKey) {
        displayName = ECSTRING(sys_intercom,intercomPttKey);
        tooltip = ECSTRING(sys_intercom,intercomPttKey_description);
        USER_ACTION(IntercomPTTKey);
    };
    class GVARMAIN(IntercomBroadcastKey) {
        displayName = ECSTRING(sys_intercom,intercomBroadcastKey);
        tooltip = ECSTRING(sys_intercom,intercomBroadcastKey_description);
        USER_ACTION(IntercomBroadcastKey);
    };
    class GVARMAIN(PreviousIntercom) {
        displayName = ECSTRING(sys_intercom,previousIntercomKey);
        tooltip = ECSTRING(sys_intercom,previousIntercomKey_description);
        USER_ACTION(PreviousIntercom);
    };
    class GVARMAIN(NextIntercom) {
        displayName = ECSTRING(sys_intercom,nextIntercomKey);
        tooltip = ECSTRING(sys_intercom,nextIntercomKey_description);
        USER_ACTION(NextIntercom);
    };
    class GVARMAIN(AddPreviousIntercom) {
        displayName = ECSTRING(sys_intercom,addPreviousIntercomKey);
        tooltip = ECSTRING(sys_intercom,addPreviousIntercomKey_description);
        USER_ACTION(AddPreviousIntercom);
    };
    class GVARMAIN(AddNextIntercom) {
        displayName = ECSTRING(sys_intercom,addNextIntercomKey);
        tooltip = ECSTRING(sys_intercom,addNextIntercomKey_description);
        USER_ACTION(AddNextIntercom);
    };
    class GVARMAIN(PreviousWorkKnob) {
        displayName = ECSTRING(sys_intercom,previousWorkKnobKey);
        tooltip = ECSTRING(sys_intercom,previousWorkKnobKey_description);
        USER_ACTION(tre_sys_intercom_previousWorkKnob);
    };
    class GVARMAIN(NextWorkKnob) {
        displayName = ECSTRING(sys_intercom,nextWorkKnobKey);
        tooltip = ECSTRING(sys_intercom,nextWorkKnobKey_description);
        USER_ACTION(tre_sys_intercom_nextWorkKnob);
    };
    class GVARMAIN(IntercomOpenGui) {
        displayName = ECSTRING(sys_intercom,openGui);
        tooltip = "";
        USER_ACTION(tre_sys_intercom_openGui);
    };
    class GVARMAIN(GodModeCurrentChannel) {
        displayName = ECSTRING(sys_godmode,currentChannelPttKey);
        tooltip = ECSTRING(sys_godmode,currentChannelPttKey_description);
        USER_ACTION_CATEGORY(GodModePTTKeyCurrentChannel,STR_TRE_sys_godmode_godMode);
    };
    class GVARMAIN(GodModeGroup1) {
        displayName = ECSTRING(sys_godmode,group1PttKey);
        tooltip = ECSTRING(sys_godmode,group1PttKey_description);
        USER_ACTION_CATEGORY(GodModePTTKeyGroup1,STR_TRE_sys_godmode_godMode);
    };
    class GVARMAIN(GodModeGroup2) {
        displayName = ECSTRING(sys_godmode,group2PttKey);
        tooltip = ECSTRING(sys_godmode,group2PttKey_description);
        USER_ACTION_CATEGORY(GodModePTTKeyGroup2,STR_TRE_sys_godmode_godMode);
    };
    class GVARMAIN(GodModeGroup3) {
        displayName = ECSTRING(sys_godmode,group3PttKey);
        tooltip = ECSTRING(sys_godmode,group3PttKey_description);
        USER_ACTION_CATEGORY(GodModePTTKeyGroup3,STR_TRE_sys_godmode_godMode);
    };
    class GVARMAIN(ZeusTalkFromCamera) {
        displayName = ECSTRING(sys_zeus,SpeakFromCamera);
        tooltip = ECSTRING(sys_zeus,SpeakFromCamera_Description);
        USER_ACTION_CATEGORY(ZeusTalkFromCamera,str_a3_cfghints_curator_curator_displayname);
    };
};

class UserActionGroups {
    class PREFIX {
        name = "TRE";
        isAddon = 1;
        group[] = {
            QGVARMAIN(DefaultPTTKey),
            QGVARMAIN(AltPTTKey1),
            QGVARMAIN(AltPTTKey2),
            QGVARMAIN(AltPTTKey3),
            QGVARMAIN(ReceiverPTTKey1),
            QGVARMAIN(ReceiverPTTKey2),
            QGVARMAIN(QuickSwitch),
            QGVARMAIN(CycleRadio),
            QGVARMAIN(OpenRadio),
            QGVARMAIN(PreviousChannel),
            QGVARMAIN(NextChannel),
            QGVARMAIN(RadioLeftEar),
            QGVARMAIN(RadioBothEars),
            QGVARMAIN(RadioRightEar),
            QGVARMAIN(Headset),
            QGVARMAIN(AntennaDirToggle),
            QGVARMAIN(BabelCycle),
            QGVARMAIN(VolumeControl),
            QGVARMAIN(CycleVoice)
        };
    };
    class GVARMAIN(intercom) {
        name = "TRE Intercom";
        isAddon = 1;
        group[] = {
            QGVARMAIN(IntercomPTTKey),
            QGVARMAIN(IntercomBroadcastKey),
            QGVARMAIN(PreviousIntercom),
            QGVARMAIN(NextIntercom),
            QGVARMAIN(AddPreviousIntercom),
            QGVARMAIN(AddNextIntercom),
            QGVARMAIN(PreviousWorkKnob),
            QGVARMAIN(NextWorkKnob),
            QGVARMAIN(IntercomOpenGui)
        };
    };
    class GVARMAIN(godMode) {
        name = "TRE God Mode";
        isAddon = 1;
        group[] = {
            QGVARMAIN(GodModeCurrentChannel),
            QGVARMAIN(GodModeGroup1),
            QGVARMAIN(GodModeGroup2),
            QGVARMAIN(GodModeGroup3)
        };
    };
    class GVARMAIN(zeus) {
        name = "TRE Zeus";
        isAddon = 1;
        group[] = {
            QGVARMAIN(ZeusTalkFromCamera)
        };
    };
};
