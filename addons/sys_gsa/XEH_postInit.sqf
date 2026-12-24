#include "script_component.hpp"

[QGVAR(notifyPlayer), {
    params ["_text"];

    [[ICON_RADIO_CALL], [_text]] call CBA_fnc_notify;
}] call CBA_fnc_addEventHandler;

if (isServer) then {
    [QGVAR(placeStakes), LINKFUNC(placeStakes)] call CBA_fnc_addEventHandler;
};
[QUOTE(MAST_BASE_CLASS), "init", LINKFUNC(initMast), true, [], true] call CBA_fnc_addClassEventHandler;

// Without the ACE interaction menu the antenna mast is used from the scroll menu
if (hasInterface && {!isClass (configFile >> "CfgPatches" >> "ace_interact_menu")}) then {
    [QUOTE(MAST_BASE_CLASS), "init", LINKFUNC(addMastActions), true, [], true] call CBA_fnc_addClassEventHandler;

    ["unit", {
        params ["_unit", "_oldUnit"];
        if (!isNull _oldUnit) then {
            _oldUnit removeAction (_oldUnit getVariable [QGVAR(deployAction), -1]);
        };
        if (isNull _unit) exitWith {};
        private _action = _unit addAction [
            localize LSTRING(deployMast),
            {
                params ["", "_unit"];
                [_unit] call FUNC(previewMast);
            },
            nil, 1, false, true, "",
            QUOTE(_this == _target && {[_this] call FUNC(canDeployMast)})
        ];
        _unit setVariable [QGVAR(deployAction), _action];
    }, true] call CBA_fnc_addPlayerEventHandler;
};
