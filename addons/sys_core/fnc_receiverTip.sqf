#include "script_component.hpp"
/*
 * Author: TRE
 * Reminds the player once per profile to bind the PRC-163 receiver talk keys when one of them is unbound.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_core_fnc_receiverTip
 *
 * Public: No
 */
if (!GVAR(radioHints) || {profileNamespace getVariable [QGVAR(receiverTipSeen), false]}) exitWith {};
private _unbound = [1, 2] findIf {
    private _keys = ["TRE", format ["ReceiverPTTKey%1", _x]] call CBA_fnc_getKeybind;
    ((_keys param [8, []]) findIf {(_x select 0) > 0}) == -1
};
if (_unbound >= 0) then {
    [localize LSTRING(receiverTip)] call FUNC(radioHint);
    profileNamespace setVariable [QGVAR(receiverTipSeen), true];
    saveProfileNamespace;
};
