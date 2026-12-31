#include "script_component.hpp"
/*
 * Author: Zsombi
 * Restores the data of all radios from fnc_packRadioData. Every radio gets its own copy of its channels.
 *
 * Arguments:
 * 0: Field names of the channels <ARRAY>
 * 1: Different channels <ARRAY>
 * 2: Different channel lists <ARRAY>
 * 3: Radio IDs <ARRAY>
 * 4: Serialized data of each radio <ARRAY>
 *
 * Return Value:
 * Radio data <HASH>
 *
 * Example:
 * _packedData call tre_sys_data_fnc_unpackRadioData
 *
 * Public: No
 */

params ["_fieldSets", "_channels", "_lists", "_radioIds", "_radios"];

private _radioData = HASH_CREATE;
{
    _x params ["_fields", "_values"];
    private _radio = HASH_CREATE;
    {
        private _value = _values select _forEachIndex;
        if (IS_ARRAY(_value) && {(_value param [0, ""]) isEqualTo CHANNEL_LIST}) then {
            _value = (_lists select (_value select 1)) apply {
                private _channelValues = _channels select _x;
                private _channel = HASH_CREATE;
                {
                    _channel setVariable [_x, _channelValues select _forEachIndex];
                } forEach (_fieldSets select (_channelValues select -1));
                _channel
            };
        } else {
            _value = _value call FUNC(deserialize);
        };
        HASH_SET(_radio,_x,_value);
    } forEach _fields;
    HASH_SET(_radioData,_radioIds select _forEachIndex,_radio);
} forEach _radios;

_radioData
