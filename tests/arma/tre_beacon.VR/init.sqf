// Beacon Hunt, single-player VR training range.
if (!hasInterface || {!isServer}) exitWith {};
waitUntil {time > 0 && {!isNull player}};
if (isNil "tre_api_fnc_addBeacon") exitWith {hint "Load the TRE beacon test build."};

if (backpack player == "") then {player addBackpack "B_AssaultPack_rgr"};
{if !(_x in items player) then {player addItem _x}} forEach ["TRE_DirectionFinder", "TRE_EmergencyBeacon"];
if !(("TRE_DirectionFinder" in items player) && {"TRE_EmergencyBeacon" in items player}) exitWith {
    diag_log "TRE Beacon Hunt | Equipment missing";
    hint "Insufficient inventory space for the two instruments.";
};
player enableStamina false;
TRE_demo_case = createVehicle ["TRE_BeaconStation", player getPos [2,0], [], 0, "CAN_COLLIDE"];
TRE_demo_case allowDamage false;
TRE_demo_jamming = false;
TRE_demo_freq = 243;
TRE_demo_fnc_place = {
    params [["_bench", false]];
    private _pos = if (_bench) then {player getPos [1.6, getDir player]} else {player getPos [200 + random 150, random 360]};
    _pos set [2, 0];
    TRE_demo_case setPosATL _pos;
    TRE_demo_case setDir (player getDir TRE_demo_case);
    TRE_demo_found = _bench;
    TRE_demo_start = time;
    tre_sys_beacon_links = [];
    tre_sys_beacon_samples = createHashMap;
    tre_sys_beacon_peak = 0;
    TRE_demo_on = true;
    [TRE_demo_case, true] call tre_api_fnc_setBeaconState;
};

// Check the mission API and antenna pattern before starting.
if !(
    [TRE_demo_case, 243, 500] call tre_api_fnc_addBeacon
    && {!([TRE_demo_case] call tre_api_fnc_addBeacon)}
    && {[TRE_demo_case, false] call tre_api_fnc_setBeaconState}
    && {[TRE_demo_case] call tre_api_fnc_removeBeacon}
    && {!([objNull] call tre_api_fnc_addBeacon)}
    && {[TRE_demo_case] call tre_api_fnc_addBeacon}
    && {abs (([-70, 0] call tre_sys_beacon_fnc_directionalLevel) + 70) < 0.1}
    && {abs (([-70, 90] call tre_sys_beacon_fnc_directionalLevel) + 90) < 0.1}
    && {abs (([-70, 180] call tre_sys_beacon_fnc_directionalLevel) + 110) < 0.1}
) exitWith {diag_log "TRE Beacon Hunt | API test failed"; hint "Beacon self-test failed."};

[] call TRE_demo_fnc_place;
private _jammer = createVehicle ["Land_Portable_generator_F", player getPos [30, 210], [], 0, "NONE"];
TRE_demo_jammer = [_jammer, 100, [242.9, 243.1], [], false, 1, false] call tre_api_fnc_addJammer;

player addAction ["Training | New search", {
    [] call TRE_demo_fnc_place;
    systemChat format ["New search on %1 MHz. Sweep slowly.", TRE_demo_freq];
}, nil, 1.5, false, true];
player addAction ["Training | Place target at my feet", {
    [true] call TRE_demo_fnc_place;
    hintSilent "Look down at the RB-2. Try ATT on the receiver if the meter is full.";
}, nil, 1.4, false, true];
player addAction ["Training | Switch target frequency", {
    TRE_demo_freq = [243, 121.5] select (TRE_demo_freq == 243);
    [TRE_demo_case] call tre_api_fnc_removeBeacon;
    [TRE_demo_case, TRE_demo_freq, 500, TRE_demo_on] call tre_api_fnc_addBeacon;
    systemChat format ["Target set to %1 MHz. Retune the DF-2 with MHz.", TRE_demo_freq];
}, nil, 1.3, false, true];
player addAction ["Training | Toggle target power", {
    TRE_demo_on = !TRE_demo_on;
    [TRE_demo_case, TRE_demo_on] call tre_api_fnc_setBeaconState;
    systemChat (["Target off", "Target transmitting"] select TRE_demo_on);
}, nil, 1.2, false, true];
player addAction ["Training | Toggle 243 MHz jammer", {
    TRE_demo_jamming = !TRE_demo_jamming;
    [TRE_demo_jammer, TRE_demo_jamming] call tre_api_fnc_setJammerState;
    systemChat (["Jammer off", "243 MHz jammer on"] select TRE_demo_jamming);
}, nil, 1.1, false, true];

if !([] call tre_sys_beacon_fnc_toggleReceiver) exitWith {hint "Could not start the DF-2."};
diag_log format ["TRE Beacon Hunt | Ready. Instruments issued. Target %1, dimensions %2", typeOf TRE_demo_case, boundingBoxReal TRE_demo_case];
hintSilent "DF-2   /   243 MHz\n\nTurn toward the longest bar. Walk that heading and sweep again.\n\nUse the scroll menu to open either instrument. VOL enables sound. ATT reduces a full reading.";
while {alive player} do {
    if (!TRE_demo_found && {player distance2D TRE_demo_case < 4}) then {
        TRE_demo_found = true;
        hintSilent format ["RB-2 FOUND   /   %1 s\n\nLook for the flashing red light. Choose New search to try another bearing.", round (time - TRE_demo_start)];
    };
    sleep 0.5;
};
