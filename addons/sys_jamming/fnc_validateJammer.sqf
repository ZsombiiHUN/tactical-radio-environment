#include "script_component.hpp"
/*
 * Author: TRE
 * Checks a jammer entry (fnc_addJammer) and returns it tidied up (band low to high, each side once). Used where a
 * jammer is added and again by the server for every jammer a client sends, so a bad entry never reaches the jammer
 * lists every machine computes with.
 *
 * Arguments:
 * 0: Jammer entry: object, power (W), band [lowest, highest] (MHz), sides, on, antenna height (m), follow owner <ARRAY>
 *
 * Return Value:
 * [Error ("" when fine), tidied entry ([] on error)] <ARRAY>
 *
 * Example:
 * [[tower1, 2000, [30, 88], [], true, -1, true]] call tre_sys_jamming_fnc_validateJammer
 *
 * Public: No
 */

params [["_entry", [], [[]]]];

if (count _entry != JAMMER_ENTRY_SIZE) exitWith {
    [format ["entry must have %1 values, got %2", JAMMER_ENTRY_SIZE, count _entry], []]
};
_entry params ["_object", "_power", "_band", "_sides", "_on", "_height", "_followOwner"];

private _isNumber = { _this isEqualType 0 && {finite _this} };

private _error = call {
    if (!(_object isEqualType objNull) || {isNull _object}) exitWith { "no object" };
    if (!(_power call _isNumber) || {_power < JAMMER_POWER_MIN} || {_power > JAMMER_POWER_MAX}) exitWith {
        format ["power must be %1 to %2 W, got %3", JAMMER_POWER_MIN, JAMMER_POWER_MAX, _power]
    };
    if (!(_band isEqualTypeArray [0, 0]) || {!((_band select 0) call _isNumber)} || {!((_band select 1) call _isNumber)}
        || {((_band select 0) min (_band select 1)) < JAMMER_BAND_LOWEST} || {((_band select 0) max (_band select 1)) > JAMMER_BAND_HIGHEST}) exitWith {
        format ["band must be [lowest MHz, highest MHz] within %1 to %2 MHz, got %3", JAMMER_BAND_LOWEST, JAMMER_BAND_HIGHEST, _band]
    };
    if (!(_sides isEqualType []) || {count _sides > JAMMER_SIDES_MAX} || {_sides isNotEqualTo [] && {!(_sides isEqualTypeAll west)}}) exitWith {
        format ["sides must be an array of up to %1 sides, got %2", JAMMER_SIDES_MAX, _sides]
    };
    if !(_on isEqualType true) exitWith { format ["on must be true or false, got %1", _on] };
    if (!(_height call _isNumber) || {_height < -1} || {_height > JAMMER_HEIGHT_MAX}) exitWith {
        format ["antenna height must be -1 (automatic) or 0 to %1 m, got %2", JAMMER_HEIGHT_MAX, _height]
    };
    if !(_followOwner isEqualType true) exitWith { format ["follow owner must be true or false, got %1", _followOwner] };
    ""
};

if (_error != "") exitWith { [_error, []] };

["", [
    _object,
    _power,
    [(_band select 0) min (_band select 1), (_band select 0) max (_band select 1)],
    _sides arrayIntersect _sides,
    _on,
    _height,
    _followOwner
]]
