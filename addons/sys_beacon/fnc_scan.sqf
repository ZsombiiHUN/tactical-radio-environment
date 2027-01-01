#include "script_component.hpp"
/*
 * Author: TRE
 * Once a second: signal levels of the beacons this machine can hear, and the player's message when their own one changed. No
 * signal is worked out without a beacon and a receiver on its frequency.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_beacon_fnc_scan
 *
 * Public: No
 */

if (GVAR(sources) isEqualTo [] && {!GVAR(transmitting)} && {count GVAR(samples) == 0} && {!GVAR(receiverActive)}) exitWith {};
private _index = GVAR(sources) findIf {(_x select 0) isEqualTo player && {_x select 3} && {_x select 4}};
private _on = _index >= 0;
private _mode = if (_on) then { GVAR(sources) select _index select 6 } else { MODE_OFF };
GVAR(transmitting) = _on;
if (_mode != GVAR(sentMode)) then {
    GVAR(sentMode) = _mode;
    if (_on) then {
        GVAR(personalSerial) = GVAR(sources) select _index select 5;
        systemChat format [localize LSTRING(on), MODE_NAMES select _mode];
    } else {
        private _deployed = GVAR(sources) findIf {(_x select 5) == GVAR(personalSerial) && {!(_x select 4)}} >= 0;
        systemChat localize ([LSTRING(off), LSTRING(deployed)] select _deployed);
        GVAR(personalSerial) = -1;
    };
};

private _sources = GVAR(sources) select {IS_SENDING(_x) && {CAN_CARRY(_x select 0)} && {(_x select 0) != player}};
if ((_sources isEqualTo [] && {!GVAR(receiverActive)}) || {!ACRE_MAP_LOADED} || {!alive player} || {ACRE_IS_SPECTATOR} || {IS_MUTED(player)}) exitWith {
    GVAR(samples) = createHashMap;
    GVAR(finderLinks) = [];
};

private _current = createHashMap;
// What the DF-2 hears: [[position ASL, level (dBm), reflections, jammer], ...]
private _links = [];
private _eye = eyePos player;
private _walls = if (GVAR(receiverActive) && {GVAR(reflections)}) then { [_eye] call FUNC(walls) } else { [] };
private _hear = {
    params ["_position", "_level", "_jammer"];
    _links pushBack [_position, _level, [_position, _eye, _walls] call FUNC(reflections), _jammer];
};
private _jobs = [];
private _playRadio = diag_tickTime >= GVAR(nextRadioPulse);
// Keep slow rounds audible even with more than 16 matching links.
private _maxAge = 5 max (2 + ceil (count GVAR(samples) / 4));
{
    _x params ["_key", "_frequency", "_antenna", "_squelch", "_jam", "_radio", "_gain", "_ear"];
    private _best = -1000;
    private _finder = _radio == "";
    if (_finder && {_jam > -1000}) then {
        { [_x select 0, _x select 1, true] call _hear } forEach ([_jam, _frequency, _eye] call FUNC(jammerShares));
    };
    {
        _x params ["_source", "_frequencies", "_power", "", "", "_id"];
        private _match = _frequencies findIf {abs (_frequency - _x) < 0.0005};
        if (_match >= 0) then {
            private _mhz = _frequencies select _match;
            private _path = format ["%1/%2/%3", _key, _id, _mhz];
            private _sample = GVAR(samples) getOrDefault [_path, [-1e9, -1000, -1e9]];
            _current set [_path, _sample];
            _jobs pushBack [_source, _mhz, _power, _antenna, _sample];
            if (diag_tickTime - (_sample select 0) < _maxAge) then {
                private _level = _sample select 1;
                if (_finder) exitWith {
                    // The jammers are heard from their own direction instead
                    if (_level > -1000) then { [[_source, 0.1] call EFUNC(sys_jamming,jammerAntennaPosition), _level, false] call _hear };
                };
                if (_jam > -1000) then {
                    _level = ([[0, _level], _jam, [RADIO_MIN, RADIO_MAX]] call EFUNC(sys_jamming,jammedSignal)) select 1;
                };
                if (_level > _squelch) then { _best = _best max _level };
            };
        };
    } forEach _sources;

    if (_playRadio && {!_finder} && {_best > _squelch}) then {
        if !("TRE_BeaconPulse" in EGVAR(sys_sounds,loadedSounds)) then {
            LOAD_SOUND(TRE_BeaconPulse);
        } else {
            private _volume = _gain * GVAR(radioVolume) * linearConversion [_squelch, _squelch + 30, _best, 0.045, 0.18, true];
            GVAR(nextRadioPulse) = diag_tickTime + 3;
            [_radio, "TRE_BeaconPulse", [0, 0, 0], [0, 1, 0], _volume, _ear] call EFUNC(sys_radio,playRadioSound);
        };
    };
} forEach ([_sources] call FUNC(receivers));
GVAR(samples) = _current;
GVAR(finderLinks) = _links;

// The extension queue is shared with live voice. Rotate through the links and
// discard late replies naturally: each callback holds its own sample array.
private _count = count _jobs;
for "_i" from 1 to (4 min _count) do {
    GVAR(cursor) = GVAR(cursor) mod _count;
    (_jobs select GVAR(cursor)) params ["_source", "_mhz", "_power", "_antenna", "_sample"];
    GVAR(cursor) = GVAR(cursor) + 1;
    if (diag_tickTime - (_sample select 2) >= 3) then {
        _antenna params ["_class", "_holder", "_position", "_dir", "_up"];
        private _tx = [_source, 0.1] call EFUNC(sys_jamming,jammerAntennaPosition);
        private _sent = diag_tickTime;
        _sample set [2, _sent];
        [
            _mhz, _power,
            [BEACON_ANTENNA, _tx, vectorDir _source, [0, 0, 1], _source],
            [_class, _position, _dir, _up, _holder],
            {
                params ["_dbm", "_args"];
                _args params ["_sample", "_sent"];
                if ((_sample select 2) == _sent) then {
                    _sample set [0, diag_tickTime];
                    _sample set [1, _dbm];
                    _sample set [2, -1e9];
                };
            },
            [_sample, _sent]
        ] call EFUNC(api,calculateSignal);
    };
};
