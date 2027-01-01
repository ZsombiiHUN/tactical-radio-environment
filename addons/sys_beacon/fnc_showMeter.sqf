#include "script_component.hpp"
/*
 * Author: TRE
 * Ten times a second: draws the open panel or the small readout of the DF-2, and closes them when the device is gone.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_beacon_fnc_showMeter
 *
 * Public: No
 */

disableSerialization;
private _display = findDisplay PANEL_ID;
private _dialog = !isNull _display;
if (!_dialog && {!GVAR(receiverActive)}) exitWith {};
private _ready = alive player && {!ACRE_IS_SPECTATOR} && {!IS_MUTED(player)};
private _items = items player;
if (GVAR(receiverActive) && {!_ready || {GVAR(receiver) != player} || {!(RECEIVER_ITEM in _items)}}) then {
    [] call FUNC(toggleReceiver);
};

private _tx = _dialog && {_display getVariable [QGVAR(tx), false]};
if (_dialog && {!_ready || {(_display getVariable [QGVAR(unit), objNull]) != player}
    || {!(([RECEIVER_ITEM, BEACON_ITEM] select _tx) in _items)}}) exitWith {_display closeDisplay 2};
if (!_dialog) then {
    if (GVAR(receiverActive)) then {
        _display = uiNamespace getVariable [QGVAR(display), displayNull];
        if (isNull _display) then {
            DF_LAYER cutRsc [QGVAR(meter), "PLAIN", 0, false];
            _display = uiNamespace getVariable [QGVAR(display), displayNull];
        };
        if (!isNull _display && {isNull (_display displayCtrl 100)}) then {
            [_display, false] call FUNC(drawPanel);
        };
    };
};
if (isNull _display) exitWith {};

if (!_tx) exitWith { [_display] call FUNC(renderFinder) };

// RB-2: the knob turns, the lamp blinks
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
