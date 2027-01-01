#include "script_component.hpp"
/*
 * Author: TRE
 * Ten times a second: knob and lamp on the open panel of the RB-2. Closes it when the device is gone.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_beacon_fnc_showBeacon
 *
 * Public: No
 */

disableSerialization;
private _display = findDisplay PANEL_ID;
if (isNull _display || {!(_display getVariable [QGVAR(tx), false])}) exitWith {};
if (!alive player || {ACRE_IS_SPECTATOR} || {IS_MUTED(player)} || {(_display getVariable [QGVAR(unit), objNull]) != player}
    || {!(BEACON_ITEM in items player)}) exitWith { _display closeDisplay 2 };

private _knob = _display displayCtrl IDC_KNOB;
private _picture = format [QPATHTOF(data\rb2_mode_%1_ca.paa), GVAR(mode)];
if (ctrlText _knob != _picture) then { _knob ctrlSetText _picture };
private _pattern = GVAR(sentMode);
private _time = diag_tickTime;
if (_time < GVAR(testUntil)) then {
    _pattern = MODE_3BCN;
    _time = LAMP_PERIOD - (GVAR(testUntil) - _time);
};
private _sky = !SENDS_406(_pattern) || {GVAR(satellite) && {[player] call FUNC(skyView)}};
(_display displayCtrl IDC_LAMP) ctrlSetTextColor ([[0, 0, 0, 0], [0.35, 1, 0.25, 1], [1, 0.2, 0.1, 1]] select ([_pattern, _time, _sky] call FUNC(lampState)));
