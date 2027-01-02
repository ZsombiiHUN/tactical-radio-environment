#include "script_component.hpp"
/*
 * Author: mrschick
 * When run locally, it will set the currently carried radios to the selected channels.
 *
 * Arguments:
 * 0: Radio setting <ARRAY>
 * - 0: Radio Type (Base Class) <STRING>
 * - 1: Radio Channel or [Channel, Block] or [M1, M2] or Frequency (MHz or [MHz, KHz]) <NUMBER or ARRAY>
 * N: Further radio settings <ARRAY>
 *
 * Return Value:
 * Successful <BOOL>
 *
 * Example:
 * _success = [ ["ACRE_PRC343", [2,3]], ["ACRE_PRC152", 3], ["ACRE_PRC77", [31,15]] ] call tre_api_fnc_setupRadios;
 * // Will set PRC343 to Ch2 Blk3, PRC152 to Ch3 and PRC77 to 31.15 MHz
 *
 * _success = [ ["ACRE_PRC343", 6], ["ACRE_PRC152", 2], ["ACRE_PRC152", 3] ] call tre_api_fnc_setupRadios;
 * // Will set PRC343 to Ch6 Blk1, the first PRC152 to Ch2 and the second PRC152 to Ch3
 *
 * _success = [ ["ACRE_SEM52SL", 8], ["ACRE_SEM70", [34,075]] ] call tre_api_fnc_setupRadios;
 * // Will set SEM52SL to Ch8 and SEM70 to 34.075 MHz
 *
 * _success = [ ["ACRE_PRC163", [3,5]] ] call tre_api_fnc_setupRadios;
 * // Will set M1 of the PRC163 to preset 3 and M2 to preset 5. A single number sets the channel in focus
 *
 * Public: Yes
 */

// A copy: applied settings are deleted from it below
private _settings = +_this;

// Abort if argument is empty or not an array
if ((_settings isEqualTo []) || {!((_settings select 0) isEqualType [])}) exitWith {
    WARNING_1("Attempted to import radio setup %1, aborting because it's empty or of the wrong format",_settings);
    false
};

// Wait for radio initialization before attempting to iterate through them
[{
    [] call EFUNC(api,isInitialized)
}, {
    params ["_settings"];

    private _radios = [] call EFUNC(sys_data,getPlayerRadioList);

    // Abort if carrying no radios
    if (_radios isEqualTo []) exitWith {
        WARNING_1("Attempted to import radio setup %1, aborting due to no radios carried",_settings);
        false
    };

    { // iterate through carried radios
        private _radio = _x;
        private _radioBaseClass = [_radio] call EFUNC(sys_radio,getRadioBaseClassname);

        // iterate through arguments and set up radio if baseclass matches
        for "_i" from 0 to count(_settings)-1 do {
            (_settings select _i) params ["_radioType", "_channel"];
            // Skip setting if its type doesn't match current radio baseclass
            if (_radioType != _radioBaseClass) then { continue };

            [_radio, _channel] call EFUNC(sys_radio,applyChannel);
            [_radio, false] call EFUNC(sys_radio,rememberChannel);

            INFO_2("Applied radio setup %1 onto carried radio %2",_settings select _i,_radio);

            // Delete applied setting and break out to handle next radio
            _settings deleteAt _i;
            break;
        };
    } forEach _radios;
}, [_settings]] call CBA_fnc_waitUntilAndExecute;

true
