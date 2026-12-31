#include "script_component.hpp"
/*
 * Author: Zsombi
 * Packs the data of all radios for a joining player. Radios of a model mostly have the same channels, so every different
 * channel, and every different list of channels, is only included once. The values themselves are sent, not a reference to a
 * preset, because presets can differ between machines.
 *
 * Arguments:
 * 0: Radio data <HASH>
 *
 * Return Value:
 * 0: Field names of the channels, one array for each combination <ARRAY>
 * 1: Different channels, their values followed by the index of their field names <ARRAY>
 * 2: Different channel lists, as indices of channels <ARRAY>
 * 3: Radio IDs <ARRAY>
 * 4: Serialized data of each radio, with [CHANNEL_LIST, index] for its channels <ARRAY>
 *
 * Example:
 * [tre_sys_data_radioData] call tre_sys_data_fnc_packRadioData
 *
 * Public: No
 */

params ["_radioData"];

private _fieldSets = [];
private _fieldSetInfo = createHashMap; // field names -> [index, sample of the values, channels with these fields]
private _channels = [];
private _lists = [];
private _listIndices = createHashMap;

// Channels change seldom from one to the next, these are the ones of the last channel
private _lastFields = [];
private _fieldSet = -1;
private _sample = [];
private _channelIndices = createHashMap;

private _fnc_packChannels = {
    private _plain = true;
    private _list = _this apply {
        private _channel = _x;
        private _fields = allVariables _channel;
        private _values = _fields apply {_channel getVariable _x};

        if (_fields isNotEqualTo _lastFields) then {
            (_fieldSetInfo getOrDefault [_fields, [-1, [], createHashMap]]) params ["_newSet", "_newSample", "_newIndices"];
            _lastFields = _fields;
            _fieldSet = _newSet;
            _sample = _newSample;
            _channelIndices = _newIndices;
        };

        // Only numbers, strings and booleans can be compared safely, everything else is sent the usual way
        if (_fieldSet == -1 || {!(_values isEqualTypeArray _sample)}) then {
            if (_values findIf {isNil "_x" || {!(_x isEqualTypeAny [0, "", true])}} != -1) then {
                _plain = false;
            } else {
                if (_fieldSet == -1) then { _fieldSet = _fieldSets pushBack _fields; };
                _sample = +_values;
                _fieldSetInfo set [_fields, [_fieldSet, _sample, _channelIndices]];
            };
        };

        if (_plain) then {
            private _index = _channelIndices getOrDefault [_values, -1];
            if (_index == -1) then {
                _index = _channels pushBack (_values + [_fieldSet]);
                _channelIndices set [_values, _index];
            };
            _index
        } else {
            -1
        };
    };

    if (!_plain) exitWith { _this call FUNC(serialize) };

    private _index = _listIndices getOrDefault [_list, -1];
    if (_index == -1) then {
        _index = _lists pushBack _list;
        _listIndices set [_list, _index];
    };
    [CHANNEL_LIST, _index]
};

private _radioIds = HASH_KEYS(_radioData);
private _radios = _radioIds apply {
    private _radio = HASH_GET(_radioData,_x);
    private _fields = HASH_KEYS(_radio);
    private _values = _fields apply {
        private _value = HASH_GET(_radio,_x);
        if (IS_ARRAY(_value) && {_value isNotEqualTo []} && {_value isEqualTypeAll locationNull} && {_value findIf {!IS_HASH(_x)} == -1}) then {
            _value call _fnc_packChannels
        } else {
            _value call FUNC(serialize)
        };
    };
    [_fields, _values]
};

[_fieldSets, _channels, _lists, _radioIds, _radios]
