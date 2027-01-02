#include "script_component.hpp"
/*
 * Author: TRE
 * One line about a radio: name, channel and what the radio calls it. The AN/PRC-163 shows M1 and M2.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Short, without the AN/ in front <BOOL> (default: false)
 *
 * Return Value:
 * Text <STRING>
 *
 * Example:
 * ["ACRE_PRC152_ID_1"] call tre_sys_radiosetup_fnc_radioText
 *
 * Public: No
 */

params ["_radio", ["_short", false]];

private _name = [_radio] call EFUNC(api,getDisplayName);
if (_short) then {_name = (_name splitString "/") select -1};
if !([_radio] call EFUNC(sys_data,isRadioInitialized)) exitWith {_name};

private _channel = if (BASE_RADIO(_radio) == "ACRE_PRC163") then {
    private _channels = [_radio, "getState", "channels"] call EFUNC(sys_data,dataEvent);
    private _texts = [];
    {
        private _preset = _x select 0;
        _texts pushBack format ["M%1 %2 %3", _forEachIndex + 1, [_preset + 1, 2] call CBA_fnc_formatNumber, HASH_GET((_channels select _preset),"description")];
    } forEach ([_radio, "getState", "receivers"] call EFUNC(sys_data,dataEvent));
    _texts joinString " / "
} else {
    [_radio, "getListInfo"] call EFUNC(sys_data,dataEvent)
};
format ["%1: %2", _name, _channel]
