#include "script_component.hpp"
/*
 * Author: TRE
 * Gives a personal radio its place among the carried radios of the same model: 0 for the first PRC-152, 1 for the
 * second. Radio IDs change every mission, the place does not. A radio keeps it until it leaves the inventory.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 *
 * Return Value:
 * Place, counted from 0 <NUMBER>
 *
 * Example:
 * ["acre_prc152_id_1"] call tre_sys_radio_fnc_radioSlot
 *
 * Public: No
 */

params ["_id"];
_id = toLower _id;
private _slot = GVAR(radioSlots) getOrDefault [_id, -1];
if (_slot >= 0) exitWith {_slot};

private _model = [_id] call FUNC(getRadioBaseClassname);
private _carried = ([player] call EFUNC(sys_core,getGear)) select {_x != _id && {([_x] call FUNC(getRadioBaseClassname)) == _model}};
private _used = _carried apply {GVAR(radioSlots) getOrDefault [_x, -1]};
_slot = 0;
while {_slot in _used} do {_slot = _slot + 1};
GVAR(radioSlots) set [_id, _slot];

_slot
