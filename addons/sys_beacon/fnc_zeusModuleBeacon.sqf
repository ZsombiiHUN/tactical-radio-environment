#include "script_component.hpp"
/*
 * Author: TRE
 * Zeus module. On an object: makes it a homing beacon, or changes the one it already is. On the ground: puts an RB-2
 * there. With Zeus Enhanced loaded, a dialog asks for the settings; otherwise it is a standard beacon, and placing the
 * module on a beacon removes it, as the jammer module does. The server makes the change (fnc_zeusRequest).
 *
 * Arguments:
 * 0: Module <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [module] call tre_sys_beacon_fnc_zeusModuleBeacon
 *
 * Public: No
 */

params ["_logic"];

if (!local _logic) exitWith {};

private _mouseOver = missionNamespace getVariable ["bis_fnc_curatorObjectPlaced_mouseOver", [""]];
private _target = [objNull, _mouseOver select 1] select ((_mouseOver select 0) isEqualTo "OBJECT");
if (isNull _target) then {
    _target = attachedTo _logic;
};
private _position = getPosASL _logic;
deleteVehicle _logic;

private _entry = [];
if (isNull _target) then {
    _target = _position;
} else {
    _entry = GVAR(sources) param [GVAR(sources) findIf {(_x select 0) isEqualTo _target}, []];
};
// The player's own RB-2: its knob belongs to them
if (_entry isNotEqualTo [] && {_entry select 4}) exitWith {
    [objNull, localize LSTRING(zeus_personal)] call BIS_fnc_showCuratorFeedbackMessage;
};
if (_target isEqualType objNull && {!CAN_CARRY(_target)}) exitWith {
    [objNull, localize LSTRING(zeus_destroyed)] call BIS_fnc_showCuratorFeedbackMessage;
};

private _send = {
    params ["_target", "_state", "_frequencies", "_power", "_weak", "_minutes", "_message"];
    private _request = [_target, _state, _frequencies, _power, _weak, _minutes];
    if (isServer) then {
        _request call FUNC(zeusRequest);
    } else {
        _request remoteExecCall [QFUNC(zeusRequest), 2];
    };
    [objNull, localize _message] call BIS_fnc_showCuratorFeedbackMessage;
};

if (isNil "zen_dialog_fnc_create") exitWith {
    private _remove = _entry isNotEqualTo [];
    [_target, [ZEUS_ON, ZEUS_REMOVE] select _remove, HOMING_MHZ, BEACON_MW, false, 0, [LSTRING(zeus_added), LSTRING(zeus_removed)] select _remove] call _send;
};

// The settings it has now, or those of a new beacon
private _new = _entry isEqualTo [];
private _state = ZEUS_ON;
private _frequencies = HOMING_MHZ;
private _power = BEACON_MW;
private _battery = [false, 0];
if (!_new) then {
    _state = [ZEUS_OFF, ZEUS_ON] select (_entry select 3);
    _frequencies = _entry select 1;
    _power = _entry select 2;
    _battery = _entry select 8;
};
private _choices = +ZEUS_MHZ;
private _names = ["121.5 + 243 MHz", "121.5 MHz", "243 MHz"];
// One a mission script gave it
if !(_frequencies in _choices) then {
    _choices pushBack _frequencies;
    _names pushBack format ["%1 MHz", _frequencies joinString " + "];
};
private _states = [ZEUS_ON, ZEUS_OFF];
private _stateNames = [localize LSTRING(zeus_on), localize LSTRING(zeus_off)];
if (!_new) then {
    _states pushBack ZEUS_REMOVE;
    _stateNames pushBack localize LSTRING(zeus_remove);
};

[
    localize LSTRING(zeusModuleBeacon),
    [
        ["COMBO", localize LSTRING(zeus_state), [_states, _stateNames, _states find _state], true],
        ["COMBO", localize LSTRING(zeus_frequency), [_choices, _names, _choices find _frequencies], true],
        ["SLIDER", [localize LSTRING(zeus_power), localize LSTRING(zeus_powerHint)], [1, 5000, _power, 0], true],
        ["CHECKBOX", [localize LSTRING(zeus_weak), localize LSTRING(zeus_weakHint)], _battery select 0, true],
        ["SLIDER", [localize LSTRING(zeus_minutes), localize LSTRING(zeus_minutesHint)], [0, BATTERY_MAX, _battery select 1, 0], true]
    ],
    {
        params ["_values", "_args"];
        _values params ["_state", "_frequencies", "_power", "_weak", "_minutes"];
        _args params ["_target", "_new", "_send"];
        private _message = [[LSTRING(zeus_changed), LSTRING(zeus_added)] select _new, LSTRING(zeus_removed)] select (_state == ZEUS_REMOVE);
        [_target, _state, _frequencies, round _power, _weak, round _minutes, _message] call _send;
    },
    {},
    [_target, _new, _send]
] call zen_dialog_fnc_create;
