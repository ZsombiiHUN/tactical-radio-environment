#include "script_component.hpp"

[FUNC(cleanup), CLEANUP_INTERVAL] call CBA_fnc_addPerFrameHandler;

// The server's list of jammers changed (headless clients compute jamming for their AI too)
QGVAR(globalJammers) addPublicVariableEventHandler {
    GVAR(version) = GVAR(version) + 1;
};

if (isServer) then {
    [FUNC(soldierWatch), 1] call CBA_fnc_addPerFrameHandler;
};

if (!hasInterface) exitWith {};

["unit", LINKFUNC(soldierEquip), true] call CBA_fnc_addPlayerEventHandler;
["TRE", QGVAR(openSoldierPanel), [localize LSTRING(soldier_open), localize LSTRING(soldier_description)], {
    [] call FUNC(soldierPanel)
}, "", [0, [false, false, false]]] call CBA_fnc_addKeybind;
[SOLDIER_ITEM, ["CONTAINER"], ELSTRING(sys_gui,Open), [], "", [{true}, {true}], {
    closeDialog 0;
    [{[] call FUNC(soldierPanel)}, []] call CBA_fnc_execNextFrame;
    false
}] call CBA_fnc_addItemContextMenuOption;
if (isClass (configFile >> "CfgPatches" >> "ace_interact_menu")) then {
    private _action = [QGVAR(openSoldierPanel), localize LSTRING(soldier_open), QPATHTOF(data\rj1_icon_ca.paa),
        {[] call FUNC(soldierPanel)}, {SOLDIER_ITEM in items player}
    ] call ace_interact_menu_fnc_createAction;
    ["CAManBase", 1, ["ACE_SelfActions"], _action, true] call ace_interact_menu_fnc_addActionToClass;
};
[FUNC(soldierPFH), 0.1] call CBA_fnc_addPerFrameHandler;

[{
    [FUNC(noisePFH), NOISE_INTERVAL] call CBA_fnc_addPerFrameHandler;
}, [], 1] call CBA_fnc_waitAndExecute;
