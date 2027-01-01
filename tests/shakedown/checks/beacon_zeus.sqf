// @check BEACON-04 Zeus module: adds a beacon to an object or on the ground, changes and removes it; weak and empty battery, wrecks and bodies
// @setups sp
// @tags beacon
// @timeout 100
private _r = ["p1", {
    private _r = [];
    private _entry = { tre_sys_beacon_sources param [tre_sys_beacon_sources findIf { (_x select 0) isEqualTo _this }, []] };
    zen_dialog_fnc_create = nil;
    private _place = {
        params ["_over", "_position"];
        private _logic = (createGroup sideLogic) createUnit ["Logic", _position, [], 0, "CAN_COLLIDE"];
        bis_fnc_curatorObjectPlaced_mouseOver = if (isNull _over) then { [""] } else { ["OBJECT", _over] };
        [_logic] call tre_sys_beacon_fnc_zeusModuleBeacon;
        sleep 0.3;
    };
    removeAllWeapons player;
    player addWeapon "TRE_DirectionFinder";
    player selectWeapon "TRE_DirectionFinder";
    tre_sys_beacon_frequency = 243;
    private _heli = createVehicle ["B_Heli_Light_01_F", player getPos [80, 0], [], 0, "NONE"];
    private _pilot = (createGroup west) createUnit ["B_Helipilot_F", player getPos [60, 90], [], 0, "NONE"];
    private _crate = createVehicle ["Box_NATO_Ammo_F", player getPos [60, 180], [], 0, "NONE"];

    private _curator = (createGroup sideLogic) createUnit ["ModuleCurator_F", [0, 0, 0], [], 0, "NONE"];
    player assignCurator _curator;
    waitUntil { getAssignedCuratorLogic player == _curator };

    // Without Zeus Enhanced: standard beacon, the second time it goes
    [_heli, getPosATL _heli] call _place;
    _r pushBack ((_heli call _entry) select [1, 3]);
    [_heli, getPosATL _heli] call _place;
    _r pushBack (_heli call _entry);
    // On the ground
    [objNull, player getPos [20, 270]] call _place;
    private _station = (tre_sys_beacon_sources param [0, [objNull]]) select 0;
    _r pushBack [typeOf _station, round (player distance2D _station), _station in curatorEditableObjects _curator];
    [_station] call tre_api_fnc_removeBeacon;
    deleteVehicle _station;

    // With it: what the dialog offers, and its answer
    private _asked = [];
    zen_dialog_fnc_create = { skd_zeus = _this };
    [_pilot, getPosATL _pilot] call _place;
    _asked pushBack ((skd_zeus select 1) apply { _x select 2 });
    [[1, [243], 800, false, 0], skd_zeus select 4] call (skd_zeus select 2);
    sleep 0.3;
    _r pushBack ((_pilot call _entry) select [1, 3]);
    [_pilot, getPosATL _pilot] call _place;
    _asked pushBack ((skd_zeus select 1) apply { _x select 2 });
    [[0, [121.5], 300, true, 60], skd_zeus select 4] call (skd_zeus select 2);
    sleep 0.3;
    _r pushBack [(_pilot call _entry) select [1, 3], (_pilot call _entry) select 8];
    _r pushBack [_asked select 0 select 0 select 2, _asked select 0 select 1 select 2, count (_asked select 0 select 0 select 0),
        _asked select 1 select 1 select 2, _asked select 1 select 2 select 2, count (_asked select 1 select 0 select 0)];
    [_pilot] call tre_api_fnc_removeBeacon;
    zen_dialog_fnc_create = nil;

    // Refused: wrong values, and nothing changes
    _r pushBack [
        [_crate, 1, [243], 9000, false, 0] call tre_sys_beacon_fnc_zeusRequest,
        [_crate, 7, [243], 500, false, 0] call tre_sys_beacon_fnc_zeusRequest,
        [_crate, 1, [243], 500, false, 1e6] call tre_sys_beacon_fnc_zeusRequest,
        ["crate", 1, [243], 500, false, 0] call tre_sys_beacon_fnc_zeusRequest
    ];
    sleep 0.3;
    _r pushBack (_crate call _entry);

    // Dead pilot and shot-down helicopter go on, a destroyed crate stops
    { [_x, [243], 500] call tre_api_fnc_addBeacon } forEach [_heli, _pilot, _crate];
    _pilot setDamage 1; _heli setDamage 1; _crate setDamage 1;
    sleep 9;
    _r pushBack ([_heli, _pilot, _crate] apply { (_x call _entry) isNotEqualTo [] });
    _r pushBack count tre_sys_beacon_finderLinks;
    [_heli] call tre_api_fnc_removeBeacon;

    // Weak battery: silent, heard again. Time is set forward instead of waited for
    [_pilot, true, 10] call tre_api_fnc_setBeaconBattery;
    private _battery = { tre_sys_beacon_batteries get ((_pilot call _entry) select 5) };
    private _heard = [];
    sleep 5;
    _heard pushBack count tre_sys_beacon_finderLinks;
    (call _battery) set [1, 0];
    sleep 2.5;
    _heard pushBack count tre_sys_beacon_finderLinks;
    (call _battery) set [1, 0];
    sleep 5;
    _heard pushBack count tre_sys_beacon_finderLinks;
    _r pushBack _heard;
    // A good one with an end: only its last fifth drops out, then it is off
    [_pilot, false, 10] call tre_api_fnc_setBeaconBattery;
    private _states = [];
    { (call _battery) set [0, _x]; (call _battery) set [1, 0]; sleep 1.5; _states pushBack ((_pilot call _entry) select 7) } forEach [500, 100];
    (call _battery) set [0, 0.5];
    sleep 2.5;
    _states append [(_pilot call _entry) select 3, (_pilot call _entry) select 7, count tre_sys_beacon_batteries];
    _r pushBack _states;
    // Switched on again with the same settings: a fresh battery
    [_pilot, 1, [243], 500, false, 10] call tre_sys_beacon_fnc_zeusRequest;
    sleep 0.3;
    _r pushBack [(_pilot call _entry) select 3, (call _battery) select 0 > 590];
    [_pilot] call tre_api_fnc_removeBeacon;
    { deleteVehicle _x } forEach [_heli, _pilot, _crate];
    _r
}, [], 90] call skd_fnc_on;
["what was seen", _r] call skd_fnc_evidence;
_r params ["_added", "_gone", "_ground", "_dialog", "_changed", "_asked", "_refused", "_crate", "_dead", "_links", "_weak", "_life", "_fresh"];
[_added, "==", [[121.5, 243], 500, true], "without Zeus Enhanced: standard beacon"] call skd_fnc_expect;
[_gone, "==", [], "placed again: removed"] call skd_fnc_expect;
[_ground, "==", ["TRE_BeaconStation", 20, true], "on the ground: an RB-2 there, which Zeus can move"] call skd_fnc_expect;
[_dialog, "==", [[243], 800, true], "dialog: values taken"] call skd_fnc_expect;
[_changed, "==", [[[121.5], 300, false], [true, 60]], "dialog again: values changed, switched off"] call skd_fnc_expect;
[_asked, "==", [0, 0, 2, 2, 800, 3], "dialog: starts with the present values, Remove only for a beacon"] call skd_fnc_expect;
[_refused select [1, 3], "==", [false, false, false], "wrong requests refused"] call skd_fnc_expect;
[_crate, "==", [], "nothing added by wrong requests"] call skd_fnc_expect;
[_dead, "==", [true, true, false], "helicopter wreck and body keep it, a destroyed crate does not"] call skd_fnc_expect;
[_links, "==", 2, "DF-2 hears both"] call skd_fnc_expect;
[_weak, "==", [1, 0, 1], "weak battery: heard, silent, heard"] call skd_fnc_expect;
[_life, "==", [false, true, false, false, 0], "battery life: steady, drops out in the last fifth, off"] call skd_fnc_expect;
[_fresh, "==", [true, true], "switched on again: fresh battery"] call skd_fnc_expect;
