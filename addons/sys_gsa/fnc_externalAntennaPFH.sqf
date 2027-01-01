#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Event handler to monitor if external radios can be still used by a specific player.
 *
 * - Disabled uses of external radios are:
 *   - Antenna is destroyed.
 *   - Distance between the antenna and the object holding the radio is greater than the cable is long (default 10m).
 *   - Antenna is picked up.
 *   - Nobody has had the radio for a few seconds.
 *
 * Arguments:
 *  0,0: Ground Spike Antenna <OBJECT>
 *  0,1: Radio ID <STRING>
 *  0,2: Checks in a row in which nobody had the radio, kept by this function <NUMBER> (default: 0)
 *  0,3: Unit that connected the antenna <OBJECT> (default: objNull)
 *
 * Return Value:
 * None
 *
 * Example:
 * [[cursorTarget, "acre_prc152_id_1"]] call tre_sys_gsa_externalAntennaPFH
 *
 * Public: No
 */

params ["_params"];
_params params ["_gsa", "_radioId", ["_missing", 0], ["_connectedUnit", objNull]];

private _unit = [_radioId] call EFUNC(sys_radio,getRadioObject);
private _cableLength = [_gsa] call FUNC(getCableLength);

// The server learns a moment late who has a new radio, so do not take it for lost at once
_missing = [0, _missing + 1] select (isNil "_unit");
_params set [2, _missing];
if (_missing > 0 && {_missing < RADIO_MISSING_CHECKS} && {alive _gsa} && {_radioId == (_gsa getVariable [QGVAR(connectedRadio), ""])}) exitWith {};

if (
(!alive _gsa) 
|| {isNil "_unit"} // possible if radio was removed by script
|| {!alive _unit} 
|| {_unit isKindOf "CAManBase" && {!(isPlayer _unit)}}
|| {_radioId != (_gsa getVariable [QGVAR(connectedRadio), ""])}
|| {(_unit distance _gsa) > _cableLength}
) then {
    [QGVAR(disconnectGsa), [_gsa, objNull, _radioId, _connectedUnit]] call CBA_fnc_localEvent;
};
