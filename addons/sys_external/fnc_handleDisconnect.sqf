#include "script_component.hpp"
/*
 * Author: TRE
 * Returns the radios a leaving player had borrowed to their owners. Runs on the server.
 *
 * Arguments:
 * 0: Unit of the leaving player <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_unit] call tre_sys_external_fnc_handleDisconnect
 *
 * Public: No
 */

params ["_unit"];

if (isNull _unit) exitWith {};

{
    private _radioId = _x;
    private _state = HASH_GET(HASH_GET(EGVAR(sys_data,radioData),_radioId),"radioUsedExternally");
    if (!isNil "_state" && {_state select 0} && {(_state select 1) isEqualTo _unit}) then {
        private _owner = [_radioId] call FUNC(getExternalRadioOwner);
        if (!isNull _owner) then {
            private _displayName = getText (configFile >> "CfgWeapons" >> [_radioId] call EFUNC(api,getBaseRadio) >> "displayName");
            private _message = format [localize LSTRING(hintReturnOwner), name _unit, _displayName];
            [QGVAR(stopUsingRadioLocal), [_message, _radioId], _owner] call CBA_fnc_targetEvent;
        };
        [_radioId, "setState", ["radioUsedExternally", [false, objNull]]] call EFUNC(sys_data,dataEvent);
    };
} forEach HASH_KEYS(EGVAR(sys_data,radioData));
