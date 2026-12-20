#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Returns the base classname for a given radio classname.
 *
 * Arguments:
 * 0: Classname, "" for no radio <STRING>
 *
 * Return Value:
 * Base classname, "" for no radio <STRING>
 *
 * Example:
 * ["acre_prc152_id_1"] call tre_sys_radio_fnc_getRadioBaseClassname
 *
 * Public: No
 */

params ["_radio"];

// No radio (ACRE_ACTIVE_RADIO is "" without one): an empty name is a reserved variable for the cache
if (_radio == "") exitWith {""};

if (HASH_HASKEY(GVAR(radioBaseClassCache),_radio)) exitWith {
    HASH_GET(GVAR(radioBaseClassCache),_radio);
};

private _baseClassRadio = getText (configFile >> "CfgWeapons" >> _radio >> "acre_baseClass");

if (_baseClassRadio == "") then { _baseClassRadio = _radio; };
HASH_SET(GVAR(radioBaseClassCache),_radio,_baseClassRadio);

_baseClassRadio
