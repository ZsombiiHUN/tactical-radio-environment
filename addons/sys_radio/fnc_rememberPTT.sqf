#include "script_component.hpp"
/*
 * Author: TRE
 * Saves the push-to-talk order the player chose, when Remember radio channels and push-to-talk order is on. An order with
 * vehicle or borrowed radios is not saved.
 *
 * Arguments:
 * 0: Radio IDs in push-to-talk order <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * [["acre_prc152_id_1", "acre_prc343_id_1"]] call tre_sys_radio_fnc_rememberPTT
 *
 * Public: No
 */

params ["_order"];
if (!EGVAR(sys_core,rememberChannel) || {acre_player != player}) exitWith {};
private _gear = [player] call EFUNC(sys_core,getGear);
if ((_order findIf {!((toLower _x) in _gear)}) != -1) exitWith {};

GVAR(restoredPTT) = +_order;
profileNamespace setVariable ["tre_ptt_order", _order apply {[[_x] call FUNC(getRadioBaseClassname), [_x] call FUNC(radioSlot)]}];
[] call FUNC(saveProfile);
