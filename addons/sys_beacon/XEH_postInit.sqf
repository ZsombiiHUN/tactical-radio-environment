#include "script_component.hpp"

if (isServer) then {
    [{
        if (GVAR(sources) isEqualTo [] && {count GVAR(alerts) == 0}) exitWith {};
        private _remaining = GVAR(sources) select {
            _x params ["_source", "", "", "", "_personal"];
            alive _source && {
                if (_personal) then {
                    isPlayer _source && {BEACON_ITEM in items _source}
                } else {
                    !(_source getVariable [QGVAR(dropped), false]) || {BEACON_ITEM in itemCargo _source}
                }
            }
        };
        if (count _remaining != count GVAR(sources)) then {
            GVAR(sources) = _remaining;
            publicVariable QGVAR(sources);
        };
        [] call FUNC(satellite);
    }, 1] call CBA_fnc_addPerFrameHandler;
};

if (!hasInterface || {is3DEN}) exitWith {};
["unit", LINKFUNC(equip), true] call CBA_fnc_addPlayerEventHandler;
[QGVAR(satelliteAlert), LINKFUNC(satelliteAlert)] call CBA_fnc_addEventHandler;
["TRE", QGVAR(toggleBeacon), [localize LSTRING(toggleBeacon), localize LSTRING(beaconDescription)], {
    [true] call FUNC(openPanel)
}, "", [0, [false, false, false]]] call CBA_fnc_addKeybind;
["TRE", QGVAR(toggleReceiver), [localize LSTRING(toggleReceiver), localize LSTRING(receiverDescription)], {
    [false] call FUNC(openPanel)
}, "", [0, [false, false, false]]] call CBA_fnc_addKeybind;

["#Item", ["CONTAINER"], ELSTRING(sys_gui,Open), [], "", [
    {true}, {params ["", "", "_item"]; _item in [BEACON_ITEM, RECEIVER_ITEM]}
], {
    params ["", "", "_item"];
    closeDialog 0;
    [{_this call FUNC(openPanel)}, [_item == BEACON_ITEM]] call CBA_fnc_execNextFrame;
    false
}] call CBA_fnc_addItemContextMenuOption;

if (isClass (configFile >> "CfgPatches" >> "ace_interact_menu")) then {
    private _beacon = [QGVAR(toggleBeacon), localize LSTRING(toggleBeacon), QPATHTOF(rb2_icon_ca.paa),
        {[true] call FUNC(openPanel)}, {BEACON_ITEM in items player}
    ] call ace_interact_menu_fnc_createAction;
    private _receiver = [QGVAR(toggleReceiver), localize LSTRING(toggleReceiver), QPATHTOF(df2_icon_ca.paa),
        {[false] call FUNC(openPanel)}, {RECEIVER_ITEM in items player}
    ] call ace_interact_menu_fnc_createAction;
    ["CAManBase", 1, ["ACE_SelfActions"], _beacon, true] call ace_interact_menu_fnc_addActionToClass;
    ["CAManBase", 1, ["ACE_SelfActions"], _receiver, true] call ace_interact_menu_fnc_addActionToClass;
};

[FUNC(scan), 1] call CBA_fnc_addPerFrameHandler;
[FUNC(showMeter), 0.1] call CBA_fnc_addPerFrameHandler;
[FUNC(syncMode), 0.1] call CBA_fnc_addPerFrameHandler;
[FUNC(lights), 0.1] call CBA_fnc_addPerFrameHandler;
