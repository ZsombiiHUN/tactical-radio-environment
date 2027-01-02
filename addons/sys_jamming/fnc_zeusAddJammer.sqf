#include "script_component.hpp"
/*
 * Author: TRE
 * Adds the global jammer of the Zeus module and tells the Zeus whether it worked, once the server has answered.
 *
 * Arguments:
 * 0: Object the jammer is on <OBJECT>
 * 1: Transmit power (W) <NUMBER>
 * 2: Band [lowest, highest] (MHz) <ARRAY>
 * 3: Sides it does not affect, or -1 for the owner's side <ARRAY, NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [tower1, 2000, [30, 88], -1] call tre_sys_jamming_fnc_zeusAddJammer
 *
 * Public: No
 */

params ["_object", "_power", "_band", "_sides"];

private _id = [_object, _power, _band, _sides, true] call FUNC(addJammer);
if (_id == "") exitWith {
    [objNull, localize LSTRING(zeus_notAdded)] call BIS_fnc_showCuratorFeedbackMessage;
};

// Kept when the answer is late or the jammer refused: the module only looks at IDs of jammers that exist
_object setVariable [QGVAR(jammerId), _id, true];
GVAR(zeusRequests) set [_id, false];

private _finish = {
    params ["_id"];
    GVAR(zeusRequests) deleteAt _id;
    private _text = [LSTRING(zeus_notAdded), LSTRING(zeus_added)] select (_id in GVAR(globalJammers));
    [objNull, localize _text] call BIS_fnc_showCuratorFeedbackMessage;
};

[{
    params ["_id"];
    _id in GVAR(globalJammers) || {GVAR(zeusRequests) getOrDefault [_id, true]}
}, _finish, [_id], ZEUS_ANSWER_TIMEOUT, _finish] call CBA_fnc_waitUntilAndExecute;
