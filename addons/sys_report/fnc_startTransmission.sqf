#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Starts recording a radio transmission for the radio report. Transmissions of other sides are left out, so the report
 * never gives away their frequencies.
 *
 * Arguments:
 * 0: Talker <OBJECT>
 * 1: Radio ID the talker transmits on <STRING>
 *
 * Return Value:
 * None
 *
 * Example:
 * [player, "ACRE_PRC152_ID_1"] call tre_sys_report_fnc_startTransmission
 *
 * Public: No
 */

params ["_unit", "_radioId"];

if (!GVAR(enabled) || {isNull _unit} || {_radioId isEqualTo ""}) exitWith {};
if (_unit != acre_player && {side group _unit != side group acre_player}) exitWith {};

[_unit] call FUNC(stopTransmission);

// The ID comes from another player's game and ends up in the report and the RPT file
if (!(_radioId isEqualType "") || {count _radioId > 64} || {!(_radioId regexMatch "[A-Za-z0-9_]+")}) then {
    _radioId = "invalid_radio_id";
};

private _clock = systemTimeUTC select [3, 3] apply {[_x, 2] call CBA_fnc_formatNumber};
// Kept on the unit: its name in text changes with its group or when it dies, and the stop has to find this again
GVAR(lastKey) = GVAR(lastKey) + 1;
private _key = GVAR(lastKey);
_unit setVariable [QGVAR(key), _key];
GVAR(active) set [_key, [_unit, [
    ["FROM", "SENT"] select (_unit == acre_player),
    [time, serverTime] select isMultiplayer,
    0,
    _radioId,
    [],
    round ((_unit distance acre_player) / 100) * 100, // the exact distance would help to find someone
    "",
    [],
    createHashMap,
    [],
    diag_tickTime,
    _clock joinString ":"
], diag_tickTime + SETTLE_TIME]];
GVAR(queue) pushBack _key;

if (GVAR(handle) < 0) then {
    GVAR(handle) = [LINKFUNC(update), 0] call CBA_fnc_addPerFrameHandler;
};
