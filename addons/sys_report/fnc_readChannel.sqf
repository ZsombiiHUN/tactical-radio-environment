#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Copies a radio channel into plain values. The data of other players' radios comes from their games, so anything of the
 * wrong type is dropped: it must neither stop the script nor put text into the report.
 *
 * Arguments:
 * 0: Channel data <HASH>
 * 1: Transmit side (true) or receive side (false) <BOOL>
 *
 * Return Value:
 * Values by CHANNEL_* index, empty without a channel <ARRAY>
 *
 * Example:
 * [["ACRE_PRC152_ID_1", "getCurrentChannelData"] call tre_sys_data_fnc_dataEvent, true] call tre_sys_report_fnc_readChannel
 *
 * Public: No
 */

params ["_data", "_transmit"];

if (isNil "_data" || {!(_data isEqualType locationNull)} || {isNull _data}) exitWith { [] };

private _number = {
    params ["_name", "_default"];
    private _value = HASH_GET(_data,_name);
    if (isNil "_value" || {!(_value isEqualType 0)} || {!finite _value}) then { _default } else { _value }
};
// Only compared, never shown
private _any = {
    params ["_name"];
    private _value = HASH_GET(_data,_name);
    if (isNil "_value" || {!(_value isEqualTypeAny [0, ""])}) then { NO_VALUE } else { _value }
};

private _mode = HASH_GET(_data,"mode");
if (isNil "_mode" || {!(_mode isEqualType "")}) then { _mode = NO_VALUE; };
private _modulation = HASH_GET(_data,"modulation");
if (isNil "_modulation" || {!(_modulation isEqualType "")} || {count _modulation > 8} || {!(_modulation regexMatch "[A-Za-z0-9]+")}) then {
    _modulation = NO_VALUE;
};

[
    toLower _mode,
    [["frequencyRX", "frequencyTX"] select _transmit, -1] call _number,
    _modulation,
    (["encryption", 0] call _number) == 1,
    ["TEK"] call _any,
    ["trafficRate"] call _any,
    [["CTCSSRx", "CTCSSTx"] select _transmit, -1] call _number,
    ["power", 0] call _number
]
