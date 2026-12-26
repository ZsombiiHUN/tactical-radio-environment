#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Core function for calling the signal calculation (extension): every antenna pair of the two radios, with the
 * surroundings of each antenna (fnc_getAntennaEnvironment).
 *
 * Arguments:
 * 0: Frequency <NUMBER>
 * 1: Power <NUMBER>
 * 2: Receiving Radio ID <STRING>
 * 3: Transmitting Radio ID <STRING>
 *
 * Return Value:
 * Tuple of power and maximum signal strength <ARRAY>
 *
 * Example:
 * [30, 5000, "ACRE_PRC343_ID_1", "ACRE_PRC343_ID_2"] call tre_sys_signal_fnc_getSignalCore
 *
 * Public: No
 */

// Results must not arrive while a round is still being sent
if (canSuspend) exitWith {
    private _arguments = _this;
    private "_return";
    isNil { _return = _arguments call FUNC(getSignalCore) };
    _return
};

params ["_f", "_mW", "_receiverClass", "_transmitterClass"];

// Cached per transmitter/receiver pair: two local radios hearing the same transmitter have their own antennas and sensitivity
private _entry = [_transmitterClass, _receiverClass] call FUNC(getSignalCacheEntry);
private _count = (_entry select 0) max 0;
if (_count == 0) then {
    private _rxAntennas = [_receiverClass] call EFUNC(sys_components,findAntenna);
    private _txAntennas = [_transmitterClass] call EFUNC(sys_components,findAntenna);

    {
        private _txAntenna = _x;
        {
            private _rxAntenna = _x;
            private _txEnvironment = [_txAntenna select 1, _txAntenna select 2, _rxAntenna select 2] call FUNC(getAntennaEnvironment);
            private _rxEnvironment = [_rxAntenna select 1, _rxAntenna select 2, _txAntenna select 2] call FUNC(getAntennaEnvironment);

            _count = _count + 1;
            private _id = format ["%1_%2_%3_%4", _transmitterClass, (_txAntenna select 0), _receiverClass, (_rxAntenna select 0)];
            [
                "process_signal",
                [
                    0, // propagation model: there is only one now, the argument is kept for the layout
                    _id,
                    (_txAntenna select 2),
                    (_txAntenna select 3),
                    (_txAntenna select 0),
                    (_rxAntenna select 2),
                    (_rxAntenna select 3),
                    (_rxAntenna select 0),
                    _f,
                    _mW,
                    GVAR(terrainScaling),
                    diag_tickTime,
                    ACRE_SIGNAL_DEBUGGING,
                    GVAR(omnidirectionalRadios)
                ] + _txEnvironment + _rxEnvironment + [_txAntenna select 4, _rxAntenna select 4],
                2,
                FUNC(handleSignalReturn),
                [_transmitterClass, _receiverClass, _entry]
            ] call EFUNC(sys_core,callExt);
        } forEach _rxAntennas;
    } forEach _txAntennas;
    _entry set [0, _count];
};
_entry params ["", "_maxSignal", "", "_Px"];

if (ACRE_SIGNAL_DEBUGGING > 0) then {
    private _signalTrace = missionNamespace getVariable [_transmitterClass + "_signal_trace", []];
    _signalTrace pushBack _maxSignal;
    missionNamespace setVariable [_transmitterClass + "_signal_trace", _signalTrace];
};

[_Px, _maxSignal]
