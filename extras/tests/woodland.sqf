// Run on an isolated Altis server with TRE and CBA. Clears the local tree sample cache.
private _check = {
    params ["_ok", "_name"];
    diag_log format ["WOOD78 %1 %2", ["FAIL","PASS"] select _ok, _name];
};
// [depth, canopy height]: most checks look at the depth only
private _depthAndHeight = tre_sys_signal_fnc_getWoodlandDepth;
private _depth = { (_this call tre_sys_signal_fnc_getWoodlandDepth) select 0 };
private _env = tre_sys_signal_fnc_getAntennaEnvironment;
private _a = [14400,22000,78];
private _east = _a vectorAdd [300,0,0];
private _west = _a vectorAdd [-300,0,0];
private _obj = "Land_HelipadEmpty_F" createVehicleLocal _a;
// Reproducible sample counts. Dense trees to the west, open ground east.
tre_sys_signal_woodlandPaths = createHashMap;
tre_sys_signal_woodlandSamples = createHashMap;
for "_i" from -230 to 230 step 20 do {
    tre_sys_signal_woodlandSamples set [str [14400 + _i,22000], [diag_tickTime + 60,[0,6] select (_i < 0)]];
};
private _out = [_obj,_a,_east] call _env;
private _in = [_obj,_a,_west] call _env;
[(_out select 1) == 4 && {(_out select 3) == 0} && {(_in select 3) == 240}, "opposite receivers share only local clutter"] call _check;
[([_obj,_a,_east] call _env) isEqualTo _out && {count _out == 7}, "repeat and extension layout"] call _check;
[([_a,_a] call _depth) == 0, "coincident"] call _check;
[([_a,_a vectorAdd [0,0,90]] call _depth) == 0, "vertical"] call _check;
[([_a,_a vectorAdd [-100,0,0]] call _depth) == 100, "short path cap"] call _check;
tre_sys_signal_woodlandSamples set ["[14395,22000]", [diag_tickTime + 60,6]];
[([_a,_a vectorAdd [-10,0,0]] call _depth) == 10, "partial step"] call _check;
tre_sys_signal_woodlandPaths = createHashMap;
tre_sys_signal_woodlandSamples set ["[14370,22000]", [diag_tickTime + 60,0]];
[([_a,_west] call _depth) == 220, "single gap"] call _check;
tre_sys_signal_woodlandPaths = createHashMap;
tre_sys_signal_woodlandSamples set ["[14350,22000]", [diag_tickTime + 60,0]];
[([_a,_west] call _depth) == 20, "end of stand"] call _check;
tre_sys_signal_woodlandPaths = createHashMap;
tre_sys_signal_woodlandSamples set ["[14390,22000]", [diag_tickTime + 60,1]];
[abs (([_a,_west] call _depth) - 20/3) < 0.01, "partial density"] call _check;
tre_sys_signal_woodlandPaths = createHashMap;
tre_sys_signal_woodlandSamples set ["[14390,22000]", [diag_tickTime + 60,6,9]];
tre_sys_signal_woodlandSamples set ["[14370,22000]", [diag_tickTime + 60,6,9]];
private _dh = [_a,_a vectorAdd [-40,0,0]] call _depthAndHeight;
[(_dh select 0) == 40 && {(_dh select 1) == 9}, "canopy height of the trees on the path"] call _check;
tre_sys_signal_woodlandPaths = createHashMap;
tre_sys_signal_woodlandSamples = createHashMap;
private _b = [23200,18000,40];
private _open = [_obj,_b,_b vectorAdd [300,0,0]] call _env;
[(_open select 1) == 0 && {(_open select 3) == 0} && {(_open select 2) == 0} && {count tre_sys_signal_woodlandSamples <= 2}, "open ground stops after two empty samples"] call _check;
// In the open facing a forest that starts 20 m away: the trees ahead count, with their canopy
tre_sys_signal_woodlandPaths = createHashMap;
tre_sys_signal_woodlandSamples = createHashMap;
for "_i" from 10 to 230 step 20 do {
    tre_sys_signal_woodlandSamples set [str [23200 + _i,18000], [diag_tickTime + 60,[0,6] select (_i > 10),12]];
    tre_sys_signal_woodlandSamples set [str [23200 - _i,18000], [diag_tickTime + 60,[0,6] select (_i > 30),12]];
};
private _facing = [_obj,_b,_b vectorAdd [300,0,0]] call _env;
[(_facing select 1) == 0 && {(_facing select 3) == 220} && {(_facing select 2) == 12}, "open antenna facing a forest counts it"] call _check;
private _far = [_obj,_b,_b vectorAdd [-300,0,0]] call _env;
[(_far select 3) == 0 && {(_far select 2) == 0}, "forest beyond two empty samples does not count"] call _check;
[([_obj,_b,_b vectorAdd [300,0,0]] call _env) isEqualTo _facing && {count _facing == 7}, "open path repeat and layout"] call _check;
private _start = diag_tickTime;
private _paths = [];
for "_i" from 0 to 99 do {
    private _p = [14000 + 80 * (_i mod 10),21600 + 80 * floor (_i/10),80];
    for "_j" from 0 to 315 step 45 do {
        private _q = _p vectorAdd [300 * sin _j,300 * cos _j,0];
        private _e = [_obj,_p,_q] call _env;
        if ((_e select 1) == 4) then { _paths pushBack [_p,_q,_e select 3]; };
    };
};
diag_log format ["WOOD78 real paths %1 time %2",count _paths,diag_tickTime - _start];
[count _paths > 0 && {_paths findIf {(_x select 2) < 0 || {(_x select 2) > 240}} == -1}, "real woodland bounds"] call _check;
private _idx = _paths findIf {
    _x params ["_p","_q","_d"];
    _d <= 20 && {count (nearestTerrainObjects [_q,["TREE","SMALL TREE"],30,false,true]) < 15} &&
    {([_p,_p vectorAdd (_p vectorDiff _q)] call _depth) >= 120}
};
[_idx >= 0,"real edge facing open and dense forest"] call _check;
if (_idx >= 0) then {diag_log format ["WOOD78 EDGE %1",_paths select _idx]};
private _t = diag_tickTime;
private _reference = [_a,_east] call _depth;
private _stable = true;
isNil {
    for "_i" from 1 to 1000 do {
        if (([_a,_east] call _depth) != _reference) then { _stable = false; };
    };
};
[_stable, "stationary link stability"] call _check;
diag_log format ["WOOD78 cached 1000 calls ms %1",1000 * (diag_tickTime - _t)];
deleteVehicle _obj;
diag_log "WOOD78 DONE";
