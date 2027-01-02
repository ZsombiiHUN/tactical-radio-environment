#include "script_component.hpp"
/*
 * Author: TRE
 * Player: sets channel, channel name, ear and talk keys of the carried radios for a setup.
 *
 * Arguments:
 * 0: Rows, one for each radio <ARRAY>
 * 1: Talk keys in the order of the rows <BOOL>
 * 2: Tell the player <BOOL>
 *
 * Return Value:
 * None
 *
 * Example:
 * [_rows, true, true] call tre_sys_radiosetup_fnc_tuneRadios
 *
 * Public: No
 */

params ["_rows", "_keys", "_notify"];

private _carried = CARRIED_RADIOS(player);
private _set = [];
{
    _x params ["_class", "_channel", "", "_ear", "_name"];
    private _index = _carried findIf {BASE_RADIO(_x) == _class};
    if (_index == -1) then {continue};
    private _radio = _carried deleteAt _index;
    _set pushBack _radio;
    private _dual = _class == "ACRE_PRC163";

    // On two receivers, each can be left as it is (fnc_applyChannel skips what is below 1)
    if ((_channel isEqualType [] && {_channel isNotEqualTo [NO_CHANGE, NO_CHANGE]}) || {_channel isEqualType 0 && {_channel != NO_CHANGE}}) then {
        [_radio, _channel] call EFUNC(sys_radio,applyChannel);
        [_radio, false] call EFUNC(sys_radio,rememberChannel);
    };

    if (_ear != EAR_KEEP) then {
        if (_dual) then {
            private _receivers = +([_radio, "getState", "receivers"] call EFUNC(sys_data,dataEvent));
            {
                _x set [2, if (_ear == EAR_SPLIT) then {[EAR_LEFT, EAR_RIGHT] select _forEachIndex} else {_ear}];
            } forEach _receivers;
            [_radio, "setStateCritical", ["receivers", _receivers]] call EFUNC(sys_data,dataEvent);
        } else {
            [_radio, "setSpatial", [_ear, EAR_BOTH] select (_ear == EAR_SPLIT)] call EFUNC(sys_data,dataEvent);
        };
    };

    // The name belongs to the channel of this radio, so every machine and later players see it
    private _field = getText (configFile >> "CfgWeapons" >> _class >> "tre_channelNameField");
    if (_name != "" && {_field != ""}) then {
        private _number = if (_dual) then {
            (([_radio, "getState", "receivers"] call EFUNC(sys_data,dataEvent)) select 0) select 0
        } else {
            [_radio, "getCurrentChannel"] call EFUNC(sys_data,dataEvent)
        };
        private _data = HASH_COPY(([ARR_3(_radio,"getState","channels")] call EFUNC(sys_data,dataEvent)) select _number);
        HASH_SET(_data,_field,_name);
        [_radio, "setChannelData", [_number, _data]] call EFUNC(sys_data,dataEvent);
    };
} forEach _rows;
if (_set isEqualTo []) exitWith {};

if (_keys) then {
    [_set + _carried] call EFUNC(api,setMultiPushToTalkAssignment);
    [_set select 0] call EFUNC(sys_radio,setActiveRadio);
};
if (_notify) then {
    private _lines = [[LLSTRING(notify), 1.2]];
    {_lines pushBack [[_x] call FUNC(radioText)]} forEach _set;
    _lines call CBA_fnc_notify;
};
nil
