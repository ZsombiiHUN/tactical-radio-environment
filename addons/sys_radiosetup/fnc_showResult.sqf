#include "script_component.hpp"
/*
 * Author: TRE
 * Tells the Zeus what became of a request.
 *
 * Arguments:
 * 0: "sent", "vehicle", "refused" or "noRoom" <STRING>
 * 1: Values for the text <ARRAY>
 *
 * Return Value:
 * None
 *
 * Example:
 * ["sent", [12]] call tre_sys_radiosetup_fnc_showResult
 *
 * Public: No
 */

params [["_result", "", [""]], ["_values", [], [[]]]];

if (!hasInterface) exitWith {};
private _text = switch (_result) do {
    case "sent": {
        _values params [["_count", 0, [0]]];
        [format [LLSTRING(result_sent), _count], LLSTRING(result_nobody)] select (_count == 0)
    };
    case "vehicle": {LLSTRING(result_vehicle)};
    case "refused": {LLSTRING(result_refused)};
    case "noRoom": {
        _values params [["_unit", objNull, [objNull]], ["_classes", [], [[]]]];
        format [LLSTRING(result_noRoom), name _unit, (_classes apply {getText (configFile >> "CfgWeapons" >> _x >> "displayName")}) joinString ", "]
    };
    default {""};
};
if (_text == "") exitWith {};

[objNull, _text] call BIS_fnc_showCuratorFeedbackMessage;
// Several answers can arrive at once, the chat keeps them all
if (_result == "noRoom") then {systemChat format ["TRE: %1", _text]};
nil
