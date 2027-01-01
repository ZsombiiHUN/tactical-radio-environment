#include "script_component.hpp"
/*
 * Author: TRE
 * Server: enters a mission beacon, or changes the values of one.
 *
 * Arguments:
 * 0: Object <OBJECT>
 * 1: One to four frequencies, 30 to 512 MHz <ARRAY>
 * 2: Power, 1 to 5000 mW <NUMBER>
 * 3: On <BOOL>
 * 4: It is a beacon already <BOOL>
 *
 * Return Value:
 * Done, false on bad arguments <BOOL>
 *
 * Example:
 * [wreck, [121.5, 243], 500, true, false] call tre_sys_beacon_fnc_register
 *
 * Public: No
 */

params ["_source", "_frequencies", "_power", "_enabled", "_change"];
private _index = GVAR(sources) findIf {(_x select 0) isEqualTo _source};
if (!CAN_CARRY(_source) || {_frequencies isEqualTo []} || {count _frequencies > 4} || {!(_frequencies isEqualTypeAll 0)}
    || {_frequencies findIf {!finite _x || {_x < 30} || {_x > 512}} >= 0}
    || {!finite _power} || {_power < 1 || {_power > 5000}}
    || {(_index >= 0) isNotEqualTo _change}) exitWith {false};

if (_change) then {
    private _entry = GVAR(sources) select _index;
    _entry set [1, +_frequencies];
    _entry set [2, _power];
    _entry set [3, _enabled];
} else {
    GVAR(serial) = GVAR(serial) + 1;
    GVAR(sources) pushBack [_source, +_frequencies, _power, _enabled, false, GVAR(serial), MODE_2BCN, false, [false, 0]];
};
publicVariable QGVAR(sources);
true
