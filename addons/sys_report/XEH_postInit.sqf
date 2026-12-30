#include "script_component.hpp"

if (!hasInterface) exitWith {};

// Events, not the receive loop: a transmission on a frequency none of the player's radios listens to never gets there
["acre_remoteStartedSpeaking", {
    params ["_unit", "_type", "_radioId"];
    if (_type == SPEAKING_TYPE_RADIO && {_unit != acre_player}) then {
        [_unit, _radioId] call FUNC(startTransmission);
    };
}] call CBA_fnc_addEventHandler;
["acre_remoteStoppedSpeaking", {
    params ["_unit"];
    [_unit] call FUNC(stopTransmission);
}] call CBA_fnc_addEventHandler;
["acre_startedSpeaking", {
    params ["_unit", "_onRadio", "_radioId"];
    if (_onRadio) then {
        [_unit, _radioId] call FUNC(startTransmission);
    };
}] call CBA_fnc_addEventHandler;
["acre_stoppedSpeaking", {
    params ["_unit"];
    [_unit] call FUNC(stopTransmission);
}] call CBA_fnc_addEventHandler;

["TRE", QGVAR(show), [LLSTRING(key), LLSTRING(key_description)], {
    [] call FUNC(showReport);
    true
}, "", [0, [false, false, false]]] call CBA_fnc_addKeybind;

// #trereport in chat: easy to tell someone who needs help. The chat has to close first.
["trereport", {
    [LINKFUNC(showReport), [], 0.2] call CBA_fnc_waitAndExecute;
}, "all"] call CBA_fnc_registerChatCommand;
