#include "script_component.hpp"
/*
 * Author: TRE
 * Zeus module Radio Check: shows the radios of a player and what keeps them from being heard.
 *
 * Arguments:
 * 0: Module, placed on a player or their vehicle <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [module] call tre_sys_radiosetup_fnc_moduleRadioCheck
 *
 * Public: No
 */

params ["_logic"];

if (!local _logic) exitWith {};
private _object = [_logic] call FUNC(moduleTarget);
private _players = (crew _object) select {isPlayer _x};
if (_players isEqualTo []) exitWith {
    [objNull, LLSTRING(check_place)] call BIS_fnc_showCuratorFeedbackMessage;
};

GVAR(checks) = createHashMap;
{
    GVAR(checks) set [netId _x, []];
    ["check", [_x]] call FUNC(sendRequest);
} forEach _players;
// Who has not answered by then has no working TRE, or is still loading
[{
    params ["_checks"];
    if (_checks isNotEqualTo GVAR(checks)) exitWith {};
    [true] call FUNC(showCheck);
}, [GVAR(checks)], 5] call CBA_fnc_waitAndExecute;
