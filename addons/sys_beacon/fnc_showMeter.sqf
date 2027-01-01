#include "script_component.hpp"
disableSerialization;
private _display = findDisplay PANEL_ID;
private _dialog = !isNull _display;
if (!_dialog && {!GVAR(receiverActive)}) exitWith {};
private _ready = alive player && {!ACRE_IS_SPECTATOR} && {!IS_MUTED(player)};
private _items = items player;
if (GVAR(receiverActive) && {!_ready || {GVAR(receiver) != player} || {!(RECEIVER_ITEM in _items)}}) then {
    [] call FUNC(toggleReceiver);
};

private _tx = _dialog && {_display getVariable [QGVAR(tx), false]};
if (_dialog && {!_ready || {(_display getVariable [QGVAR(unit), objNull]) != player}
    || {!(([RECEIVER_ITEM, BEACON_ITEM] select _tx) in _items)}}) exitWith {_display closeDisplay 2};
if (!_dialog) then {
    if (GVAR(receiverActive)) then {
        _display = uiNamespace getVariable [QGVAR(display), displayNull];
        if (isNull _display) then {
            DF_LAYER cutRsc [QGVAR(meter), "PLAIN", 0, false];
            _display = uiNamespace getVariable [QGVAR(display), displayNull];
        };
        if (!isNull _display && {isNull (_display displayCtrl 100)}) then {
            [_display, false, false] call FUNC(drawPanel);
        };
    };
};
if (isNull _display) exitWith {};

private _now = diag_tickTime;
private _header = "";
private _reading = "";
private _footer = "";
private _count = 0;
private _mark = -1;
private _led = [0,0,0,0];
private _light = [0,0,0,0];
if (_tx) then {
    private _index = GVAR(sources) findIf {(_x select 0) == player && {_x select 3} && {_x select 4}};
    private _live = _index >= 0;
    if (_live) then {GVAR(txFrequency) = GVAR(sources) select _index select 1};
    _header = format ["%1 MHz", GVAR(txFrequency)];
    _reading = "STANDBY";
    _footer = "ARM + SOS";
    if (_live) then {
        _reading = "TX   SOS";
        _footer = "500 mW";
        if ((_now mod 1.5) < 0.35) then {_led = [1,0.12,0.03,1]; _count = DF_STEPS};
    } else {
        if (_now < GVAR(armedUntil)) then {
            _reading = "ARMED";
            _footer = format ["SOS    %1 s", ceil (GVAR(armedUntil) - _now)];
            _led = [1,0.6,0.06,1];
        };
        if (_now < GVAR(testUntil)) then {
            _reading = "TEST";
            _footer = "TX INHIBIT";
            _count = DF_STEPS;
            _led = [0.4,1,0.1,1];
            _light = [0.58,0.74,0.42,0.38];
        };
    };
} else {
    if (GVAR(receiverActive)) then {
        private _heading = getDir player;
        private _best = -1000;
        {
            _x params ["_source", "_level"];
            if (alive _source) then {
                _best = _best max ([_level, (player getDir _source) - _heading] call FUNC(directionalLevel));
            };
        } forEach GVAR(links);
        _best = _best - GVAR(attenuation);
        private _strength = linearConversion [DF_MIN, DF_MAX, _best, 0, 1, true];
        private _volume = ["MUTE", "LOW", "HIGH"] select GVAR(volume);
        _header = format ["%1   %2", GVAR(frequency), _volume];
        _reading = if (_strength > 0) then {format ["%1 dBm", round _best]} else {localize LSTRING(searching)};
        if (!ACRE_MAP_LOADED) then {_reading = localize LSTRING(loading)};
        if (_strength >= 1 && {GVAR(attenuation) < 40} && {(_now mod 2) < 1}) then {
            _header = "USE ATT";
        };
        private _az = (str (1000 + ((round _heading) mod 360))) select [1,3];
        _footer = format ["%1   %2A%3", _az, ["", "P "] select GVAR(peakHold), GVAR(attenuation)];
        _count = ceil (_strength * DF_STEPS);
        if (GVAR(peakHold) && {_count > 0}) then {
            if (_count >= GVAR(peak) || {_now > GVAR(peakUntil)}) then {
                GVAR(peak) = _count;
                GVAR(peakUntil) = _now + 4;
            };
            _mark = GVAR(peak) - 1;
        };
        if (GVAR(lamp)) then {_light = [0.58,0.74,0.42,0.38]};
        if (_strength > 0) then {
            _led = [0.45,1,0.15,0.85];
            if (GVAR(volume) > 0 && {_now >= GVAR(nextPulse)}) then {
                playSoundUI ["TRE_BeaconPulse", ([0,0.12,0.28] select GVAR(volume)) * (0.45 + 0.55 * _strength)];
                GVAR(nextPulse) = _now + 3.2 - 1.7 * _strength;
            };
        };
    };
};

(_display displayCtrl 101) ctrlSetBackgroundColor _light;
(_display displayCtrl 102) ctrlSetText _header;
(_display displayCtrl 103) ctrlSetText _reading;
(_display displayCtrl 104) ctrlSetText _footer;
(_display displayCtrl 105) ctrlSetTextColor _led;
for "_i" from 0 to (DF_STEPS - 1) do {
    private _alpha = [0.06, 0.94] select (_i < _count || {_i == _mark});
    (_display displayCtrl (110 + _i)) ctrlSetBackgroundColor [0.04,0.1,0.065,_alpha];
};
