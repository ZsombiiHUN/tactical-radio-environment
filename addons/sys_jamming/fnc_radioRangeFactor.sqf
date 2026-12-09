#include "script_component.hpp"
/*
 * Author: TRE
 * Range setting under jamming of a transmitting radio's class: handheld, manpack (isPackRadio in its CfgAcreComponents
 * class) or vehicle (any radio in a vehicle rack). Cached for a few seconds, as a radio can be
 * mounted in a rack or taken out.
 *
 * Arguments:
 * 0: Transmitting radio ID <STRING>
 *
 * Return Value:
 * Range factor (1 = as the physics says) <NUMBER>
 *
 * Example:
 * ["ACRE_PRC117F_ID_1"] call tre_sys_jamming_fnc_radioRangeFactor
 *
 * Public: No
 */

params ["_radioId"];

if (isNil QGVAR(radioClasses)) then {
    GVAR(radioClasses) = createHashMap;
};

private _cached = GVAR(radioClasses) getOrDefault [_radioId, []];
private _class = "";
if (_cached isNotEqualTo [] && {(_cached select 0) > diag_tickTime}) then {
    _class = _cached select 1;
} else {
    if (([_radioId] call EFUNC(sys_rack,getRackFromRadio)) != "") then {
        _class = "vehicle";
    } else {
        private _baseClass = [_radioId] call EFUNC(sys_radio,getRadioBaseClassname);
        _class = ["handheld", "manpack"] select (getNumber (configFile >> "CfgAcreComponents" >> _baseClass >> "isPackRadio") == 1);
    };
    GVAR(radioClasses) set [_radioId, [diag_tickTime + 5, _class]];
};

private _factor = switch (_class) do {
    case "vehicle": { GVAR(rangeVehicle) };
    case "manpack": { GVAR(rangeManpack) };
    default { GVAR(rangeHandheld) };
};

_factor max 0.01
