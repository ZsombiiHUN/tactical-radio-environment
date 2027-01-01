#include "script_component.hpp"
// Once per second. No propagation work without a matching receiver and live source.
if (GVAR(sources) isEqualTo [] && {!GVAR(transmitting)} && {count GVAR(samples) == 0}) exitWith {};
private _index = GVAR(sources) findIf {(_x select 0) isEqualTo player && {_x select 3} && {_x select 4}};
private _on = _index >= 0;
if (_on isNotEqualTo GVAR(transmitting)) then {
    GVAR(transmitting) = _on;
    if (_on) then {
        GVAR(personalSerial) = GVAR(sources) select _index select 5;
        GVAR(txFrequency) = GVAR(sources) select _index select 1;
        systemChat format [localize LSTRING(on), GVAR(txFrequency)];
    } else {
        private _deployed = GVAR(sources) findIf {(_x select 5) == GVAR(personalSerial) && {!(_x select 4)}} >= 0;
        systemChat ([localize LSTRING(off), format [localize LSTRING(deployed), GVAR(txFrequency)]] select _deployed);
        GVAR(personalSerial) = -1;
    };
};

GVAR(links) = [];
private _sources = GVAR(sources) select {(_x select 3) && {alive (_x select 0)} && {(_x select 0) != player}};
if (_sources isEqualTo [] || {!ACRE_MAP_LOADED} || {!alive player} || {ACRE_IS_SPECTATOR} || {IS_MUTED(player)}) exitWith {
    GVAR(samples) = createHashMap;
};

private _current = createHashMap;
private _jobs = [];
private _playRadio = diag_tickTime >= GVAR(nextRadioPulse);
// Keep slow rounds audible even with more than 16 matching links.
private _maxAge = 5 max (2 + ceil (count GVAR(samples) / 4));
{
    _x params ["_key", "_frequency", "_antenna", "_squelch", "_jam", "_radio", "_gain", "_ear"];
    private _best = -1000;
    {
        _x params ["_source", "_mhz", "_power", "", "", "_id"];
        if (abs (_frequency - _mhz) < 0.0005) then {
            private _path = format ["%1/%2", _key, _id];
            private _sample = GVAR(samples) getOrDefault [_path, [-1e9, -1000, -1e9]];
            _current set [_path, _sample];
            _jobs pushBack [_source, _mhz, _power, _antenna, _sample];
            if (diag_tickTime - (_sample select 0) < _maxAge) then {
                private _level = _sample select 1;
                if (_jam > -1000) then {
                    _level = ([[0, _level], _jam, [DF_MIN, DF_MAX]] call EFUNC(sys_jamming,jammedSignal)) select 1;
                };
                if (_level > _squelch) then {
                    if (_radio == "") then {
                        GVAR(links) pushBack [_source, _level];
                    } else {
                        _best = _best max _level;
                    };
                };
            };
        };
    } forEach _sources;

    if (_playRadio && {_radio != ""} && {_best > _squelch}) then {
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
