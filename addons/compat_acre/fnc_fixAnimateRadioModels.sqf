#include "script_component.hpp"
/*
 * Author: TRE
 * TSP Animate - Radio shows the radio in the player's hand using ACRE2's model paths (idi\acre\addons\...).
 * TRE keeps the same models under z\tre\addons\, so point its radio library there. Entries whose model TRE
 * does not have, and entries of other mods (RHS, TFAR, ...), are left as they are.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * Number of radio models changed <NUMBER>
 *
 * Example:
 * call tre_compat_acre_fnc_fixAnimateRadioModels
 *
 * Public: No
 */

private _library = missionNamespace getVariable ["tsp_animate_radio_library", []];
if !(_library isEqualType []) exitWith {0};

private _acrePath = "idi\acre\addons\";
private _fixed = 0;
{
    if (_x isEqualType [] && {count _x > 1} && {(_x select 1) isEqualType ""}) then {
        private _model = _x select 1;
        private _at = (toLowerANSI _model) find _acrePath;
        if (_at in [0, 1]) then {
            private _treModel = "z\tre\addons\" + (_model select [_at + count _acrePath]);
            if (fileExists _treModel) then {
                _x set [1, _treModel];
                _fixed = _fixed + 1;
            } else {
                WARNING_1("Animate - Radio: no TRE model for %1",_model);
            };
        };
    };
} forEach _library;

if (_fixed > 0) then {
    INFO_1("Animate - Radio: %1 radio models pointed to TRE",_fixed);
};
_fixed
