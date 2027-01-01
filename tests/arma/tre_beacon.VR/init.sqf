// Beacon Hunt, single-player VR training range.
if (!hasInterface || {!isServer}) exitWith {};
waitUntil {time > 0 && {!isNull player}};
if (isNil "tre_api_fnc_addBeacon") exitWith {hint "Load the TRE beacon test build."};

if (backpack player == "") then {player addBackpack "B_AssaultPack_rgr"};
if !("TRE_EmergencyBeacon" in items player) then {player addItem "TRE_EmergencyBeacon"};
player addWeapon "TRE_DirectionFinder";
player selectWeapon "TRE_DirectionFinder";
if !((handgunWeapon player == "TRE_DirectionFinder") && {"TRE_EmergencyBeacon" in items player}) exitWith {
    diag_log "TRE Beacon Hunt | Equipment missing";
    hint "Insufficient inventory space for the two instruments.";
};
player enableStamina false;
TRE_demo_case = createVehicle ["TRE_BeaconStation", player getPos [2,0], [], 0, "CAN_COLLIDE"];
TRE_demo_case allowDamage false;
TRE_demo_jamming = false;
TRE_demo_fnc_place = {
    params [["_bench", false]];
    private _pos = if (_bench) then {player getPos [1.6, getDir player]} else {player getPos [200 + random 150, random 360]};
    _pos set [2, 0];
    TRE_demo_case setPosATL _pos;
    TRE_demo_case setDir (player getDir TRE_demo_case);
    TRE_demo_found = _bench;
    TRE_demo_start = time;
    tre_sys_beacon_finderLinks = [];
    tre_sys_beacon_samples = createHashMap;
    [] call tre_sys_beacon_fnc_resetMarks;
    TRE_demo_on = true;
    [TRE_demo_case, true] call tre_api_fnc_setBeaconState;
};

// Check the mission API and the two loops before starting.
if !(
    [TRE_demo_case, 243, 500] call tre_api_fnc_addBeacon
    && {!([TRE_demo_case] call tre_api_fnc_addBeacon)}
    && {[TRE_demo_case, false] call tre_api_fnc_setBeaconState}
    && {[TRE_demo_case] call tre_api_fnc_removeBeacon}
    && {!([objNull] call tre_api_fnc_addBeacon)}
    && {!([TRE_demo_case, []] call tre_api_fnc_addBeacon)}
    && {!([TRE_demo_case, [243, "121.5"]] call tre_api_fnc_addBeacon)}
    && {[TRE_demo_case] call tre_api_fnc_addBeacon}
    && {abs (([[0, 99, 0], [0, 0, 0], [0, 1, 0], false, 1.2] call tre_sys_beacon_fnc_loopSignal) - 1) < 0.01}
    && {([[0, -99, 0], [0, 0, 0], [0, 1, 0], false, 1.2] call tre_sys_beacon_fnc_loopSignal) < 0.01}
    && {([[0, 99, 0], [0, 0, 0], [0, 1, 0], true, 1.2] call tre_sys_beacon_fnc_loopSignal) < 0.01}
    && {abs (([[99, 0, 0], [0, 0, 0], [0, 1, 0], true, 1.2] call tre_sys_beacon_fnc_loopSignal) - 1) < 0.01}
) exitWith {diag_log "TRE Beacon Hunt | API test failed"; hint "Beacon self-test failed."};

[] call TRE_demo_fnc_place;
private _jammer = createVehicle ["Land_Portable_generator_F", player getPos [30, 210], [], 0, "NONE"];
TRE_demo_jammer = [_jammer, 100, [242.9, 243.1], [], false, 1, false] call tre_api_fnc_addJammer;

player addAction ["Training | New search", {
    [] call TRE_demo_fnc_place;
    systemChat "New search on 121.5 and 243 MHz. Sweep slowly.";
}, nil, 1.5, false, true];
player addAction ["Training | Place target at my feet", {
    [true] call TRE_demo_fnc_place;
    hintSilent "Look down at the RB-2. Turn up ATT DB on the DF-2 if the reading is full.";
}, nil, 1.4, false, true];
player addAction ["Training | Toggle target power", {
    TRE_demo_on = !TRE_demo_on;
    [TRE_demo_case, TRE_demo_on] call tre_api_fnc_setBeaconState;
    systemChat (["Target off", "Target transmitting"] select TRE_demo_on);
}, nil, 1.2, false, true];
player addAction ["Training | Toggle 243 MHz jammer", {
    TRE_demo_jamming = !TRE_demo_jamming;
    [TRE_demo_jammer, TRE_demo_jamming] call tre_api_fnc_setJammerState;
    systemChat (["Jammer off", "243 MHz jammer on. Press MHZ on the DF-2 for 121.5"] select TRE_demo_jamming);
}, nil, 1.1, false, true];

if !([243] call tre_sys_beacon_fnc_tuneReceiver) exitWith {hint "Could not start the DF-2."};
diag_log format ["TRE Beacon Hunt | Ready. Instruments issued. Target %1, dimensions %2", typeOf TRE_demo_case, boundingBoxReal TRE_demo_case];
hintSilent "DF-2   /   243 MHZ\n\nTurn for the highest number. Then hold the fire button and turn slowly for the lowest one: now you point at the beacon.\n\nThe scroll menu opens the panel of both instruments.";
while {alive player} do {
    if (!TRE_demo_found && {player distance2D TRE_demo_case < 4}) then {
        TRE_demo_found = true;
        hintSilent format ["RB-2 FOUND   /   %1 s\n\nLook for its blinking green lamp. Choose New search to try another bearing.", round (time - TRE_demo_start)];
    };
    sleep 0.5;
};
