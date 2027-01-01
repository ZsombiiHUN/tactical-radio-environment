// @check JOIN-01 A joining player gets the data of every radio and rack exactly as the server has it
// @setups mp
// @tags join
// @timeout 200

["server", { count (missionNamespace getVariable ["tre_sys_data_syncedClients", []]) }, ">=", 2, "clients with radio data", 40] call skd_fnc_expectOn;
["p2"] call skd_fnc_leave;

private _vehicle = ["B_MRAP_01_F", AGLToASL [4030, 4120, 0], 0] call skd_fnc_create;
["p1", { !isNull (_this select 0) }, "the vehicle exists", 10, [_vehicle]] call skd_fnc_waitUntil;
["p1", { player moveInDriver (_this select 0); true }, [_vehicle]] call skd_fnc_on;
["server", { [_this select 0] call tre_api_fnc_areVehicleRacksInitialized }, "==", true, "racks initialized", 15, [_vehicle]] call skd_fnc_expectOn;
["server", { count tre_sys_server_unacknowledgedIds }, "==", 0, "IDs nobody confirmed", 10] call skd_fnc_expectOn;

// Radios of every model, set up the way the server handles the event from a client
private _ids = [];
isNil {
    {
        private _base = _x;
        for "_i" from 1 to 3 do {
            private _id = format ["%1_id_%2", toLower _base, 400 + _i];
            _ids pushBack _id;
            tre_sys_data_radioData setVariable [_id, call tre_main_fnc_fastHashCreate];
            private _event = ["CfgAcreDataInterface", _id, "initializeComponent", [_base, [_base] call tre_sys_data_fnc_getRadioPresetName], true];
            _event call tre_sys_data_fnc_processSysEvent;
            _event call tre_sys_data_fnc_processRadioEvent;
        };
    } forEach (([] call tre_api_fnc_getAllRadios) select 0);

    // What is hard to pack: nearly the same number, other case, other types, an array, a removed field, no fields at all
    private _channels = { (tre_sys_data_radioData getVariable _this) getVariable "channels" };
    private _prc152 = "acre_prc152_id_402" call _channels;
    (_prc152 select 0) setVariable ["frequencytx", 59.3751];
    (_prc152 select 1) setVariable ["description", "fmlosvoc02"];
    (_prc152 select 2) setVariable ["tek", ""];
    (_prc152 select 3) setVariable ["tek", true];
    (_prc152 select 4) setVariable ["extra", 1];
    private _prc343 = "acre_prc343_id_402" call _channels;
    (_prc343 select 0) setVariable ["frequencytx", nil];
    ("acre_prc148_id_402" call _channels) set [0, call tre_main_fnc_fastHashCreate];
    ("acre_prc117f_id_402" call _channels) resize 5;
    (("acre_prc148_id_403" call _channels) select 3) setVariable ["list", [1, ["a", 2]]];
    (tre_sys_data_radioData getVariable "acre_prc77_id_402") setVariable ["attached", [objNull, [], "x", allPlayers select 0]];
};

["p2"] call skd_fnc_join;
["p2", { missionNamespace getVariable ["ACRE_DATA_SYNCED", false] }, "p2 has the radio data", 40] call skd_fnc_waitUntil;

// Text with every digit and the type of each value; fields are sorted, their order means nothing
// The racks and their radios as well, but not the radio p2 only got after joining
{ _ids pushBackUnique _x; _ids pushBackUnique ([_x] call tre_sys_rack_fnc_getMountedRadio) } forEach ([_vehicle] call tre_api_fnc_getVehicleRacks);
_ids = _ids - [""];
private _read = {
    TRE_test_text = {
        if (isNil "_this") exitWith { "nil" };
        if (_this isEqualType locationNull) exitWith {
            private _hash = _this;
            private _fields = allVariables _hash select { !isNil {_hash getVariable _x} };
            _fields sort true;
            "{" + ((_fields apply { _x + "=" + ((_hash getVariable _x) call TRE_test_text) }) joinString ",") + "}"
        };
        if (_this isEqualType []) exitWith { "[" + ((_this apply { if (isNil "_x") then { "nil" } else { _x call TRE_test_text } }) joinString ",") + "]" };
        if (_this isEqualType 0) exitWith { _this toFixed 6 };
        if (_this isEqualType objNull) exitWith { netId _this };
        str _this
    };
    (_this select 0) apply { hashValue ((tre_sys_data_radioData getVariable _x) call TRE_test_text) }
};
private _server = ["server", _read, [_ids], 30] call skd_fnc_on;
private _client = ["p2", _read, [_ids], 30] call skd_fnc_on;
private _different = [];
{ if (_x isNotEqualTo (_client select _forEachIndex)) then { _different pushBack (_ids select _forEachIndex) } } forEach _server;
[_different, "==", [], "radios whose data differs"] call skd_fnc_expect;
[count (_server arrayIntersect _server), ">=", 12, "different radios compared"] call skd_fnc_expect;

private _racks = { (([_this select 0] call tre_api_fnc_getVehicleRacks) apply { toLower _x + ":" + toLower ([_x] call tre_sys_rack_fnc_getMountedRadio) }) call { _this sort true; _this } };
private _serverRacks = ["server", _racks, [_vehicle]] call skd_fnc_on;
[count (_serverRacks select {"_id_" in (_x splitString ":" param [1, ""])}), ">", 0, "racks with a radio on the server"] call skd_fnc_expect;
["p2", _racks, "==", _serverRacks, "racks and their radios on p2", 10, [_vehicle]] call skd_fnc_expectOn;

// The mounted radio finds the antenna of the vehicle, through the connections of its rack
["p2", {
    private _antennas = [];
    isNil {
        private _radios = (([_this select 0] call tre_api_fnc_getVehicleRacks) apply { [_x] call tre_sys_rack_fnc_getMountedRadio }) - [""];
        { _antennas append ([_x] call tre_sys_components_fnc_findAntenna) } forEach _radios;
    };
    count _antennas
}, ">", 0, "antennas of the mounted radio on p2", 5, [_vehicle]] call skd_fnc_expectOn;

// Every radio has channels of its own
["p2", {
    private _channel = { ((tre_sys_data_radioData getVariable _this) getVariable "channels") select 7 };
    ("acre_prc152_id_401" call _channel) setVariable ["frequencytx", 77];
    ("acre_prc152_id_403" call _channel) getVariable "frequencytx"
}, "!=", 77, "a change on one radio reaches the other one"] call skd_fnc_expectOn;

["all", { { tre_sys_data_radioData setVariable [_x, nil] } forEach (_this select 0); true }, [_ids select {(_x select [count _x - 3]) in ["401", "402", "403"]}]] call skd_fnc_onEach;
