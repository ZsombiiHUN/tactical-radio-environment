#include "script_component.hpp"
/*
 * Author: TRE
 * Zeus module, placed on an object: adds a global jammer to it, or removes the jammer it already has (the server
 * lets a Zeus remove any jammer, Eden ones included, and updates the Eden module's list, fnc_serverForget). With Zeus
 * Enhanced loaded, a dialog asks for power, band and the side that is not affected; otherwise a barrage tower jammer
 * (JAMMER_DEFAULT_POWER W, JAMMER_DEFAULT_BAND) that spares the object's own side.
 *
 * Arguments:
 * 0: Module <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [module] call tre_sys_jamming_fnc_zeusModuleJammer
 *
 * Public: No
 */

params ["_logic"];

if (!local _logic) exitWith {};

private _mouseOver = missionNamespace getVariable ["bis_fnc_curatorObjectPlaced_mouseOver", [""]];
private _object = [objNull, _mouseOver select 1] select ((_mouseOver select 0) isEqualTo "OBJECT");
if (isNull _object) then {
    _object = attachedTo _logic;
};
deleteVehicle _logic;

if (isNull _object) exitWith {
    [objNull, localize LSTRING(zeus_placeOnObject)] call BIS_fnc_showCuratorFeedbackMessage;
};

private _existing = _object getVariable [QGVAR(jammerId), ""];
if (_existing != "") exitWith {
    [_existing] call FUNC(removeJammer);
    _object setVariable [QGVAR(jammerId), nil, true];
    [objNull, localize LSTRING(zeus_removed)] call BIS_fnc_showCuratorFeedbackMessage;
};

private _add = {
    params ["_object", "_power", "_band", "_sides"];
    private _id = [_object, _power, _band, _sides, true] call FUNC(addJammer);
    if (_id != "") then {
        _object setVariable [QGVAR(jammerId), _id, true];
        [objNull, localize LSTRING(zeus_added)] call BIS_fnc_showCuratorFeedbackMessage;
    };
};

if (isNil "zen_dialog_fnc_create") exitWith {
    [_object, JAMMER_DEFAULT_POWER, JAMMER_DEFAULT_BAND, -1] call _add;
};

[
    localize LSTRING(zeusModuleJammer_displayName),
    [
        ["SLIDER", [localize LSTRING(power_displayName), localize LSTRING(power_description)], [50, 10000, JAMMER_DEFAULT_POWER, 0]],
        ["COMBO", localize LSTRING(band_displayName), [
            [[30, 88], [30, 512], [225, 512], [400, 470], [2400, 2483.5], [30, 2500]],
            [localize LSTRING(band_vhfLow), localize LSTRING(band_vhfUhf), localize LSTRING(band_uhf), localize LSTRING(band_bf888s), localize LSTRING(band_prc343), localize LSTRING(band_all)],
            0
        ]],
        ["COMBO", [localize LSTRING(sides_displayName), localize LSTRING(sides_description)], [
            [-1, [], [west], [east], [independent]],
            [localize LSTRING(sides_owner), localize LSTRING(sides_nobody), localize "STR_WEST", localize "STR_EAST", localize "STR_guerrila"],
            0
        ]]
    ],
    {
        params ["_values", "_args"];
        _values params ["_power", "_band", "_sides"];
        _args params ["_object", "_add"];
        [_object, _power, _band, _sides] call _add;
    },
    {},
    [_object, _add]
] call zen_dialog_fnc_create;
