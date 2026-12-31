// @check KEYS-01 Every CBA keybind is also a native Arma 3 action that runs the same code
// @tags keybinds
// @timeout 120

["p1", { missionNamespace getVariable ["ACRE_DATA_SYNCED", false] }, "p1 has the radio data", 40] call skd_fnc_waitUntil;

// Presses or releases an action the way the game does: by running the code in its config
["p1", {
    skd_native = {
        params ["_action", "_pressed"];
        private _config = configFile >> "CfgUserActions" >> _action;
        private _code = compile getText (_config >> (["onDeactivate", "onActivate"] select _pressed));
        isNil { [_pressed] call _code };
    };
    true
}] call skd_fnc_on;

["the config is complete and the game knows the actions", {
    ["p1", {
        private _groups = "'tre' in toLower configName _x" configClasses (configFile >> "UserActionGroups");
        private _listed = [];
        { _listed append getArray (_x >> "group") } forEach _groups;
        private _defined = ("'tre_' in toLower configName _x" configClasses (configFile >> "CfgUserActions")) apply {configName _x};
        [count _groups, count _listed, _listed - _defined, _defined - _listed, _defined select {actionName _x == "" || {"STR_" in actionName _x}}]
    }, "==", [4, 33, [], [], []], "groups, actions, actions missing on either side, actions without a name", 5] call skd_fnc_expectOn;
}] call skd_fnc_step;

["every keybind has an action and every action a keybind", {
    ["p1", {
        private _defined = "'tre_' in toLower configName _x" configClasses (configFile >> "CfgUserActions");
        private _wanted = _defined apply {
            (parseSimpleArray (((getText (_x >> "onActivate")) splitString "]" select 0) + "]")) params ["_key", "", ["_category", ""]];
            toLower format ["%1$%2", ["TRE", format ["TRE %1", localize _category]] select (_category != ""), _key]
        };
        private _registered = (allVariables CBA_keybinding_actions) select {_x select [0, 3] == "tre"};
        // Handled by the spectator displays themselves
        _registered = _registered - ["tre$tre_sys_spectator_clearradios"];
        [_wanted - _registered, _registered - _wanted]
    }, "==", [[], []], "actions without a keybind, keybinds without an action", 5] call skd_fnc_expectOn;
}] call skd_fnc_step;

["push-to-talk", {
    ["p1", { player addItem "ACRE_PRC152"; true }] call skd_fnc_on;
    ["p1", { ACRE_ACTIVE_RADIO != "" && {[ACRE_ACTIVE_RADIO] call tre_sys_data_fnc_isRadioInitialized} }, "p1 has a working radio", 20] call skd_fnc_waitUntil;
    ["p1", { ["tre_AltPTTKey1", false] call skd_native; ACRE_ACTIVE_PTTKEY }, "==", -2, "a release without a press does nothing", 2] call skd_fnc_expectOn;
    ["p1", { ["tre_AltPTTKey1", true] call skd_native; true }] call skd_fnc_on;
    ["p1", { [tre_sys_core_pttKeyDown, ACRE_BROADCASTING_RADIOID == ACRE_ACTIVE_RADIO] }, "==", [true, true], "transmits while held", 3] call skd_fnc_expectOn;
    ["p1", { ["tre_AltPTTKey1", false] call skd_native; true }] call skd_fnc_on;
    ["p1", { [tre_sys_core_pttKeyDown, ACRE_ACTIVE_PTTKEY, count tre_sys_core_heldUserActions] }, "==", [false, -2, 0], "stops when released", 3] call skd_fnc_expectOn;
}] call skd_fnc_step;

["a tap and another category", {
    private _lowered = ["p1", { tre_sys_core_lowered }] call skd_fnc_on;
    ["p1", { ["tre_Headset", true] call skd_native; ["tre_Headset", false] call skd_native; true }] call skd_fnc_on;
    ["p1", { tre_sys_core_lowered }, "==", !_lowered, "headset toggled once", 3] call skd_fnc_expectOn;
    ["p1", { ["tre_Headset", true] call skd_native; ["tre_Headset", false] call skd_native; true }] call skd_fnc_on;
    // Not allowed for this player, but the key has to be found under its translated category
    ["p1", { ["tre_GodModeGroup1", true] call skd_native; "GodModePTTKeyGroup1" in tre_sys_core_heldUserActions }, "==", true, "God Mode key found", 1] call skd_fnc_expectOn;
    ["p1", { ["tre_GodModeGroup1", false] call skd_native; true }] call skd_fnc_on;
}] call skd_fnc_step;

["typing, the arsenal and dialogs", {
    ["p1", {
        private _display = findDisplay 46 createDisplay "RscDisplayEmpty";
        private _edit = _display ctrlCreate ["RscEdit", 9001];
        _edit ctrlSetPosition [0.3, 0.3, 0.3, 0.05];
        _edit ctrlCommit 0;
        ctrlSetFocus _edit;
        uiNamespace setVariable ["skd_typing", _display];
        true
    }] call skd_fnc_on;
    ["p1", { ctrlType focusedCtrl (uiNamespace getVariable "skd_typing") }, "==", 2, "the text field has the focus", 3] call skd_fnc_expectOn;
    ["p1", { ["tre_AltPTTKey1", true] call skd_native; tre_sys_core_pttKeyDown }, "==", false, "no transmission while typing", 1] call skd_fnc_expectOn;
    ["p1", { ["tre_AltPTTKey1", false] call skd_native; (uiNamespace getVariable "skd_typing") closeDisplay 0; true }] call skd_fnc_on;
    ["p1", { isNull (uiNamespace getVariable "skd_typing") }, "the text field is gone", 5] call skd_fnc_waitUntil;

    ["p1", { ["tre_OpenRadio", true] call skd_native; ["tre_OpenRadio", false] call skd_native; true }] call skd_fnc_on;
    ["p1", { dialog }, "the radio panel is open", 5] call skd_fnc_waitUntil;
    ["p1", { ["tre_AltPTTKey1", true] call skd_native; true }] call skd_fnc_on;
    ["p1", { tre_sys_core_pttKeyDown }, "==", true, "transmits with the radio panel open", 3] call skd_fnc_expectOn;
    // Opening the arsenal state while transmitting must not keep the release away
    ["p1", { tre_sys_core_arsenalOpen = true; ["tre_AltPTTKey1", false] call skd_native; true }] call skd_fnc_on;
    ["p1", { tre_sys_core_pttKeyDown }, "==", false, "the release still works", 3] call skd_fnc_expectOn;
    ["p1", { ["tre_AltPTTKey1", true] call skd_native; private _down = tre_sys_core_pttKeyDown; tre_sys_core_arsenalOpen = false; closeDialog 0; _down }, "==", false, "no transmission in the arsenal", 1] call skd_fnc_expectOn;
}] call skd_fnc_step;
