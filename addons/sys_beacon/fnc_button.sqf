#include "script_component.hpp"
params ["_key", "_tx"];
private _now = diag_tickTime;
if (_tx) exitWith {
    private _live = GVAR(sources) findIf {(_x select 0) == player && {_x select 3} && {_x select 4}} >= 0;
    if (_live && {_key != "sos"}) exitWith {};
    switch (_key) do {
        case "arm": {
            GVAR(testUntil) = -1;
            GVAR(armedUntil) = if (GVAR(armedUntil) > _now) then {-1} else {_now + 5};
        };
        case "sos": {
            if (_live || {_now < GVAR(armedUntil)}) then {
                GVAR(armedUntil) = -1;
                GVAR(testUntil) = -1;
                [!_live] call FUNC(toggleBeacon);
            };
        };
        case "test": {
            GVAR(armedUntil) = -1;
            GVAR(testUntil) = _now + 1.6;
        };
        case "mhz": {
            GVAR(armedUntil) = -1;
            GVAR(txFrequency) = [GUARD_MHZ, 121.5] select (GVAR(txFrequency) == GUARD_MHZ);
        };
    };
};

if (_key == "power") exitWith {[GVAR(frequency)] call FUNC(toggleReceiver)};
if (!GVAR(receiverActive)) exitWith {};
switch (_key) do {
    case "volume": { GVAR(volume) = (GVAR(volume) + 1) mod 3 };
    case "lamp": { GVAR(lamp) = !GVAR(lamp) };
    case "peak": { GVAR(peakHold) = !GVAR(peakHold); GVAR(peak) = 0 };
    case "attenuate": {
        GVAR(attenuation) = (GVAR(attenuation) + 20) mod 60;
        GVAR(peak) = 0;
    };
    case "mhz": {
        GVAR(frequency) = [GUARD_MHZ, 121.5] select (GVAR(frequency) == GUARD_MHZ);
        GVAR(links) = [];
        GVAR(peak) = 0;
    };
};
