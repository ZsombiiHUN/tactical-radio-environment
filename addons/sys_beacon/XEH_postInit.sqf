#include "script_component.hpp"

if (isServer) then {
    [{
        if (GVAR(sources) isEqualTo [] && {count GVAR(alerts) == 0}) exitWith {};
        private _remaining = GVAR(sources) select {
            _x params ["_source", "", "", "", "_personal"];
            CAN_CARRY(_source) && {
                if (_personal) then {
                    alive _source && {isPlayer _source} && {BEACON_ITEM in items _source}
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
        [1] call FUNC(batteries);
    }, 1] call CBA_fnc_addPerFrameHandler;
};

if (!hasInterface || {is3DEN}) exitWith {};
["unit", LINKFUNC(equip), true] call CBA_fnc_addPlayerEventHandler;
[QGVAR(satelliteAlert), LINKFUNC(satelliteAlert)] call CBA_fnc_addEventHandler;
["TRE", QGVAR(toggleBeacon), [localize LSTRING(toggleBeacon), localize LSTRING(beaconDescription)], {
    [true] call FUNC(openPanel)
}, "", [0, [false, false, false]]] call CBA_fnc_addKeybind;
["TRE", QGVAR(toggleReceiver), [localize LSTRING(toggleReceiver), localize LSTRING(toggleReceiverHint)], {
    [false] call FUNC(openPanel)
}, "", [0, [false, false, false]]] call CBA_fnc_addKeybind;
// The DF-2 without opening its panel
{
    _x params ["_name", "_text", "_arguments"];
    ["TRE", format [QGVAR(key_%1), _name], [localize _text, localize LSTRING(keyHint)],
        compile format ["if !([] call %1) exitWith {false}; %2 call %3; true", QFUNC(finderHeld), _arguments, QFUNC(button)],
        "", [0, [false, false, false]]] call CBA_fnc_addKeybind;
} forEach [
    ["mode", LSTRING(keyMode), ["mode"]],
    ["mhz", LSTRING(keyMhz), ["mhz"]],
    ["attUp", LSTRING(keyAttUp), ["att", 1]],
    ["attDown", LSTRING(keyAttDown), ["att", -1]],
    ["volumeUp", LSTRING(keyVolumeUp), ["volume", 1]],
    ["volumeDown", LSTRING(keyVolumeDown), ["volume", -1]],
    ["lamp", LSTRING(keyLamp), ["lamp"]]
];

["#Item", ["CONTAINER"], ELSTRING(sys_gui,Open), [], "", [
    {true}, {params ["", "", "_item"]; _item == BEACON_ITEM}
], {
    closeDialog 0;
    [{_this call FUNC(openPanel)}, [true]] call CBA_fnc_execNextFrame;
    false
}] call CBA_fnc_addItemContextMenuOption;

if (isClass (configFile >> "CfgPatches" >> "ace_interact_menu")) then {
    private _beacon = [QGVAR(toggleBeacon), localize LSTRING(toggleBeacon), QPATHTOF(rb2_icon_ca.paa),
        {[true] call FUNC(openPanel)}, {BEACON_ITEM in items player}
    ] call ace_interact_menu_fnc_createAction;
    private _receiver = [QGVAR(toggleReceiver), localize LSTRING(toggleReceiver), QPATHTOF(df2_icon_ca.paa),
        {[false] call FUNC(openPanel)}, {handgunWeapon player == RECEIVER_WEAPON}
    ] call ace_interact_menu_fnc_createAction;
    ["CAManBase", 1, ["ACE_SelfActions"], _beacon, true] call ace_interact_menu_fnc_addActionToClass;
    ["CAManBase", 1, ["ACE_SelfActions"], _receiver, true] call ace_interact_menu_fnc_addActionToClass;
};

[FUNC(scan), 1] call CBA_fnc_addPerFrameHandler;
[FUNC(showBeacon), 0.1] call CBA_fnc_addPerFrameHandler;
[FUNC(finderPFH), 0.1] call CBA_fnc_addPerFrameHandler;
[FUNC(syncMode), 0.1] call CBA_fnc_addPerFrameHandler;
[FUNC(lights), 0.1] call CBA_fnc_addPerFrameHandler;
