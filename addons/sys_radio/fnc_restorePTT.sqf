#include "script_component.hpp"
/*
 * Author: TRE
 * Puts the carried radios in the push-to-talk order saved by fnc_rememberPTT, when Remember radio channels and push-to-talk
 * order is on. Runs when the carried radios change, as they get their IDs one by one. An order set by something else
 * (mission, vehicle) stays.
 *
 * Arguments:
 * 0: IDs of the carried radios <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [["acre_prc152_id_1", "acre_prc343_id_1"]] call tre_sys_radio_fnc_restorePTT
 *
 * Public: No
 */

params ["_radios"];
if (!EGVAR(sys_core,rememberChannel)) exitWith {};
if ((ACRE_ASSIGNED_PTT_RADIOS select {_x in _radios}) isNotEqualTo (GVAR(restoredPTT) select {_x in _radios})) exitWith {};

private _saved = profileNamespace getVariable ["tre_ptt_order", []];
if !(_saved isEqualType []) exitWith {};
private _order = [];
{
    if (_x isEqualType [] && {_x isEqualTypeArray ["", 0]}) then {
        _x params ["_model", "_slot"];
        private _index = _radios findIf {([_x] call FUNC(getRadioBaseClassname)) == _model && {([_x] call FUNC(radioSlot)) == _slot}};
        if (_index != -1) then {_order pushBackUnique (_radios select _index)};
    };
} forEach _saved;
if (_order isEqualTo []) exitWith {};

// Two arrays: the push-to-talk code removes lost radios from the first in place
ACRE_ASSIGNED_PTT_RADIOS = +_order;
GVAR(restoredPTT) = _order;
