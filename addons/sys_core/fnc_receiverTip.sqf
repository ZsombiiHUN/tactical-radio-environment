#include "script_component.hpp"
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
