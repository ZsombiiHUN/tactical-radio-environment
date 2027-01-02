#include "script_component.hpp"
/*
 * Author: TRE
 * Player: applies the kept setup that fits, after a respawn or when joining.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_radiosetup_fnc_applyKept
 *
 * Public: No
 */

private _fitting = GVAR(keptSetups) select {[_x select 0, player] call FUNC(matches)};
if (_fitting isEqualTo []) exitWith {};

// The newest one counts
(_fitting select -1) params ["", "_rows", "_mode", "_keys", "_notify"];
[_rows, _mode, _keys, _notify, -1] call FUNC(applySetup);
nil
