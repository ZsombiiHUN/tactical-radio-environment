#include "script_component.hpp"
/*
 * Author: TRE
 * Returns the inventory item of a ground spike antenna.
 *
 * Arguments:
 * 0: Ground Spike Antenna <OBJECT>
 *
 * Return Value:
 * Item class name, "" if the antenna is gone <STRING>
 *
 * Example:
 * [cursorTarget] call tre_sys_gsa_fnc_getGsaItem
 *
 * Public: No
 */

params ["_gsa"];

switch (typeOf _gsa) do {
    case "vhf30108Item": { "ACRE_VHF30108" };
    case "vhf30108spike": { "ACRE_VHF30108SPIKE" };
    default { "" };
}
