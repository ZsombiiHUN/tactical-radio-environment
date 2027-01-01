// Saved loadouts with old radio IDs, applied at random moments as some missions do. Whatever happens, every radio must
// work afterwards. Started by init.sqf, uses its TT_ functions. Failed rounds are logged with everything they did.
TT_loadoutModels = ["acre_prc343", "acre_prc152", "acre_prc152", "acre_prc148"];
TT_loadoutLog = [];
TT_note = { TT_loadoutLog pushBack format ["%1 %2", (diag_tickTime - TT_loadoutStart) toFixed 2, _this] };

// Old IDs: mostly the ones the server hands out next, otherwise any low number
TT_oldIds = {
    TT_freeIds = nil;
    [[], {
        TT_freeIds = ["acre_prc343", "acre_prc152", "acre_prc148"] apply {
            private _index = (tre_sys_server_radioIdMap select 0) find _x;
            private _taken = if (_index == -1) then {[]} else {(tre_sys_server_radioIdMap select 1) select _index};
            private _free = [];
            for "_i" from 1 to 512 do {
                if !(_i in _taken) then {_free pushBack _i};
                if (count _free == 4) exitWith {};
            };
            [_x, _free]
        };
        publicVariable "TT_freeIds";
    }] remoteExec ["call", 2];
    [{!isNil "TT_freeIds"}, 5] call TT_wait;
    private _free = createHashMapFromArray (missionNamespace getVariable ["TT_freeIds", []]);
    private _ids = [];
    {
        private _numbers = if (random 1 < 0.75) then {_free getOrDefault [_x, [1, 2, 3, 4]]} else {[1, 2, 3, 4, 5, 6, 7, 8]};
        private _model = _x;
        _ids pushBack selectRandom ((_numbers apply {format ["%1_id_%2", _model, _x]}) - _ids);
    } forEach TT_loadoutModels;
    _ids
};
TT_oldLoadout = {
    params ["_ids"];
    private _loadout = getUnitLoadout "B_Soldier_F";
    (_loadout select 3) set [1, [[_ids select 0, 1]]];
    (_loadout select 4) set [1, [[_ids select 1, 1]]];
    _loadout set [5, ["B_Carryall_mcamo", [[_ids select 2, 1], [_ids select 3, 1]]]];
    private _item = selectRandom ["ItemRadio", "ItemRadioAcreFlagged", ""];
    (_loadout select 9) set [2, _item];
    // TRE replaces Arma's own radio with the one from its setting
    TT_expected = +TT_loadoutModels;
    if (_item == "ItemRadio" && {tre_sys_radio_defaultRadio != ""}) then {TT_expected pushBack toLower tre_sys_radio_defaultRadio};
    _loadout
};
TT_applyLoadout = {
    player setUnitLoadout _this;
    "loadout" call TT_note;
};
TT_carried = { ([player] call tre_sys_core_fnc_getGear) select {(_x select [0, 4]) == "acre"} };
TT_problems = {
    private _radios = call TT_carried;
    private _problems = [];
    private _models = _radios apply {(_x splitString "_") select [0, 2] joinString "_"};
    _models sort true;
    TT_expected sort true;
    if (_models isNotEqualTo TT_expected) then {_problems pushBack "wrong radios"};
    {
        TT_radioId = _x;
        if !("_id_" in _x) then {_problems pushBack (_x + " has no ID"); continue};
        if (([{[TT_radioId, "getOnOffState"] call tre_sys_data_fnc_dataEvent}] call TT_run) isNotEqualTo 1) then {_problems pushBack (_x + " is not on")};
        if (([{[TT_radioId] call tre_sys_external_fnc_isRadioShared}] call TT_run) isNotEqualTo false) then {_problems pushBack (_x + " cannot be shared")};
    } forEach _radios;
    _problems
};
TT_loadoutRound = {
    params ["_scenario"];
    TT_loadoutStart = diag_tickTime;
    TT_loadoutLog = [];
    private _ids = call TT_oldIds;
    private _loadout = [_ids] call TT_oldLoadout;
    (format ["%1 with %2 and %3", _scenario, _ids, (_loadout select 9) select 2]) call TT_note;
    private _pushes = 1 + floor random 4;
    switch (_scenario) do {
        case "respawn": {
            private _old = player;
            player setDamage 1;
            [{!alive player}, 5] call TT_wait;
            [{!isNull player && {alive player}}, 30] call TT_wait;
            deleteVehicle _old;
            "respawned" call TT_note;
        };
        case "arsenal": {
            [{[findDisplay 46] call tre_sys_core_fnc_arsenalOpen; true}] call TT_run;
            "arsenal open" call TT_note;
            sleep random 0.6;
        };
    };
    for "_i" from 1 to _pushes do {
        _loadout call TT_applyLoadout;
        switch (_scenario) do {
            // As soon as TRE has asked for an ID, before the answer
            case "request": { [{tre_sys_radio_requestingNewId}, 1] call TT_waitFrame };
            default { sleep random 0.6 };
        };
    };
    if (_scenario == "request") then {_loadout call TT_applyLoadout};
    if (_scenario == "arsenal") then {
        [{[displayNull] call tre_sys_core_fnc_arsenalClose; true}] call TT_run;
        "arsenal closed" call TT_note;
    };

    // Two good looks in a row, so that a radio that is about to be replaced does not count
    private _good = 0;
    private _end = diag_tickTime + 12;
    waitUntil {
        sleep 0.3;
        _good = [0, _good + 1] select (!tre_sys_radio_requestingNewId && {(call TT_problems) isEqualTo []});
        _good >= 2 || {diag_tickTime > _end}
    };
    private _problems = call TT_problems;
    TT_slowest = TT_slowest max (diag_tickTime - TT_loadoutStart);
    if (_problems isEqualTo []) then {
        // One of them on the air
        TT_radioId = selectRandom (call TT_carried);
        [{[TT_radioId] call tre_api_fnc_setCurrentRadio}] call TT_run;
        [{[-1] call tre_sys_core_fnc_handleMultiPttKeyPress}] call TT_run;
        if !([{ACRE_LOCAL_SPEAKING && {ACRE_BROADCASTING_RADIOID == TT_radioId}}, 5] call TT_wait) then {_problems pushBack (TT_radioId + " does not transmit")};
        [{[-1] call tre_sys_core_fnc_handleMultiPttKeyPressUp}] call TT_run;
        [{!ACRE_LOCAL_SPEAKING && {!tre_sys_core_pttKeyDown}}, 5] call TT_wait;
        [{ACRE_BROADCASTING_RADIOID = ""; true}] call TT_run;
    };
    if (_problems isNotEqualTo []) then {
        (format ["INFO failed round: %1 | carried %2 | %3", _problems, call TT_carried, TT_loadoutLog]) call TT_log;
    };
    _problems isEqualTo []
};
TT_waitFrame = {
    params ["_condition", "_timeout"];
    private _end = diag_tickTime + _timeout;
    waitUntil {(call _condition) || {diag_tickTime > _end}};
};
TT_slowest = 0;

waitUntil { sleep 0.5; !isNull player && {missionNamespace getVariable ["ACRE_DATA_SYNCED", false]} && {time > 1} };
[{missionNamespace getVariable ["ACRE_CORE_INIT", false]}, 120] call TT_wait;
// The first round straight after joining, when the server has handed out next to nothing
["loadouts: after joining, 1 of 1 rounds left every radio working", ["push"] call TT_loadoutRound, true] call TT_check;
{
    _x params ["_scenario", "_rounds"];
    private _good = 0;
    for "_i" from 1 to _rounds do {
        if ([_scenario] call TT_loadoutRound) then {_good = _good + 1};
    };
    [format ["loadouts: %1, rounds that left every radio working", _scenario], _good, _rounds] call TT_check;
} forEach [["push", 8], ["request", 8], ["arsenal", 5], ["respawn", 2]];
(format ["INFO loadouts: slowest round until every radio worked took %1 s", TT_slowest toFixed 1]) call TT_log;
