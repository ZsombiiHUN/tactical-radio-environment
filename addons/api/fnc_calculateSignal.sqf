#include "script_component.hpp"
/*
 * Author: TRE
 * Calculates the signal between two antennas at any position, without radios, with the same propagation model as radio
 * traffic: terrain, buildings, woodland and noise around both antennas count. The extension calculates in the
 * background and the callback gets the result.
 *
 * All calculations, also those of ongoing transmissions, share one queue: spread large numbers of requests out.
 * Jamming and a custom signal function (tre_api_fnc_setCustomSignalFunc) are not applied.
 * Needs a machine with TRE's extension, after the terrain has been loaded. Works from scheduled and unscheduled scripts.
 * Takes the same first six arguments as ACRE2's acre_api_fnc_calculateSignal. ACRE2's seventh, the signal model, is
 * ignored: TRE has one model.
 *
 * Arguments:
 * 0: Frequency (MHz) <NUMBER>
 * 1: Transmitter power (mW) <NUMBER>
 * 2: Transmitting antenna: [antenna class, position ASL, direction, up direction (default: upright), object the antenna is on (default: objNull)] <ARRAY>
 * 3: Receiving antenna, as above <ARRAY>
 * 4: Callback, runs unscheduled with [signal (dBm, -1000 for none), callback arguments] <CODE>
 * 5: Callback arguments <ANY> (default: [])
 *
 * Return Value:
 * Calculation started, the callback will run <BOOL>
 *
 * Example:
 * [60, 5000, ["ACRE_123CM_VHF_TNC", eyePos player, vectorDir player], ["ACRE_123CM_VHF_TNC", getPosASL hq, vectorDir hq], {params ["_signal"]; systemChat str _signal}] call tre_api_fnc_calculateSignal
 *
 * Public: Yes
 */

params [
    ["_frequency", 0, [0]],
    ["_power", 0, [0]],
    ["_transmitter", [], [[]]],
    ["_receiver", [], [[]]],
    ["_callback", {}, [{}]],
    ["_callbackArgs", []]
];

if !(_frequency > 0 && {_power > 0} && {finite _frequency} && {finite _power} && {_callback isNotEqualTo {}}) exitWith {
    WARNING_1("calculateSignal: frequency, power or callback is not usable: %1",_this);
    false
};

if !(missionNamespace getVariable ["ACRE_MAP_LOADED", false]) exitWith {
    WARNING("calculateSignal: the terrain is not loaded (yet), or this machine has no interface.");
    false
};

// [class as written in the config (the extension compares case), position, direction, up direction, object] or []
private _fnc_readAntenna = {
    params [
        ["_class", "", [""]],
        ["_position", [], [[]], 3],
        ["_direction", [], [[]], 3],
        ["_up", [0, 0, 0], [[]], 3], // zero: the extension takes the antenna as upright
        ["_object", objNull, [objNull]]
    ];
    private _config = configFile >> "CfgAcreComponents" >> _class;
    if (_class == "" || {!isClass _config} || {getNumber (_config >> "type") != ACRE_COMPONENT_ANTENNA}) exitWith {[]};
    if ((_position + _direction + _up) findIf {!(_x isEqualType 0) || {!finite _x}} != -1) exitWith {[]};
    if (_position isEqualTo [] || {_direction isEqualTo []} || {vectorMagnitude _direction == 0}) exitWith {[]};
    [configName _config, _position, _direction, _up, _object]
};

private _tx = _transmitter call _fnc_readAntenna;
private _rx = _receiver call _fnc_readAntenna;
if (_tx isEqualTo [] || {_rx isEqualTo []}) exitWith {
    WARNING_2("calculateSignal: antenna is not usable: transmitter %1 - receiver %2",_transmitter,_receiver);
    false
};
_tx params ["_txClass", "_txPosition", "_txDirection", "_txUp", "_txObject"];
_rx params ["_rxClass", "_rxPosition", "_rxDirection", "_rxUp", "_rxObject"];

[
    "process_signal",
    [
        0, // propagation model: there is only one
        QGVAR(calculateSignal),
        _txPosition,
        _txDirection,
        _txClass,
        _rxPosition,
        _rxDirection,
        _rxClass,
        _frequency,
        _power,
        EGVAR(sys_signal,terrainScaling),
        diag_tickTime,
        ACRE_SIGNAL_DEBUGGING,
        EGVAR(sys_signal,omnidirectionalRadios)
    ]
        + ([_txObject, _txPosition, _rxPosition] call EFUNC(sys_signal,getAntennaEnvironment))
        + ([_rxObject, _rxPosition, _txPosition] call EFUNC(sys_signal,getAntennaEnvironment))
        + [_txUp, _rxUp],
    2,
    {
        params ["_arguments", "_result"];
        _arguments params ["_callback", "_callbackArgs"];

        // No result for an antenna the extension could not load. Radios take anything below -500 dBm as no signal.
        private _signal = _result param [1, -1000];
        if (_signal < -500) then {
            _signal = -1000;
        };

        [_signal, _callbackArgs] call _callback;
    },
    [_callback, _callbackArgs]
] call EFUNC(sys_core,callExt);

true
