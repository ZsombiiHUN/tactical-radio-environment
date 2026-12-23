#include "script_component.hpp"
/*
 * Author: TRE
 * Shows a progress bar while a unit works on an antenna mast: ACE's if it is loaded, CBA's otherwise.
 *
 * Arguments:
 * 0: Unit <OBJECT>
 * 1: Title <STRING>
 * 2: Arguments for the code <ARRAY>
 * 3: Condition, checked every frame <CODE>
 * 4: Run when finished <CODE>
 *
 * The code gets the arguments as _this select 0.
 *
 * Return Value:
 * None
 *
 * Example:
 * [acre_player, "Setting up", [], {true}, {}] call tre_sys_gsa_fnc_mastProgress
 *
 * Public: No
 */

params ["_unit", "_title", "_arguments", "_condition", "_onFinish"];

private _time = [_unit] call FUNC(mastWorkTime);

if (!isNil "ace_common_fnc_progressBar") exitWith {
    if (stance _unit != "PRONE") then {
        [_unit, "AinvPknlMstpSnonWnonDnon_medic4"] call ace_common_fnc_doAnimation;
    };
    [
        _time,
        [_arguments, _unit, _condition, _onFinish],
        {
            (_this select 0) params ["_arguments", "_unit", "", "_onFinish"];
            [_unit, "", 1] call ace_common_fnc_doAnimation;
            [_arguments] call _onFinish;
        },
        {
            (_this select 0) params ["", "_unit"];
            if (alive _unit) then { [_unit, "", 1] call ace_common_fnc_doAnimation; };
        },
        _title,
        {
            (_this select 0) params ["_arguments", "", "_condition"];
            [_arguments] call _condition
        }
    ] call ace_common_fnc_progressBar;
};

_unit playActionNow "PutDown";
[_title, _time, _condition, _onFinish, {}, _arguments] call CBA_fnc_progressBar;
