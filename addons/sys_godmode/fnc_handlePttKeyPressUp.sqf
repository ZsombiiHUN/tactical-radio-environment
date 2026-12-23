#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Used to handle a keypress for God Mode PTT transmission.
 *
 * Arguments:
 * 0: Group index (0-based index) <NUMBER>
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * [1] call tre_sys_godmode_fnc_handlePttKeyPressUp
 *
 * Public: No
 */

params ["_group"];

// Whoever is speaking can always stop, also when the access was taken away in between (e.g. left Zeus)
if (!GVAR(speaking) && {!([_group] call FUNC(accessAllowed))}) exitWith { false };

private _targetUnits = GVAR(targetUnits);
[QGVAR(stopSpeaking), [EGVAR(sys_core,ts3id)], _targetUnits] call CBA_fnc_targetEvent;
GVAR(targetUnits) = [];

["stopGodModeSpeaking", ""] call EFUNC(sys_rpc,callRemoteProcedure);
GVAR(speaking) = false;

#ifndef ALLOW_EMPTY_TARGETS
if (_targetUnits isNotEqualTo []) then {
    #ifndef TEST_SELF_RX
    ["Acre_GodPingOff", [0,0,0], [0,0,0], EGVAR(sys_core,godVolume), false, false] call EFUNC(sys_sounds,playSound);
    #endif
};
#endif

[QGVAR(tx)] call EFUNC(sys_list,hideHint);

true
