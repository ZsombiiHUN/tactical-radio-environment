#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Return function for signal calculation. Will be called after signal has been calculated in the extension.
 * Every transmitter/receiver radio pair is cached separately. A round computes one signal per antenna pair;
 * when the last result of a round arrives, the best antenna pair of that round becomes the cached signal.
 * The entry is the one the round was started with. When the transmission ended meanwhile it is no longer in the cache,
 * and late results go away with it instead of ending up in the next transmission.
 *
 * Arguments:
 * 0: Radio IDs (TX and RX) and their cache entry <ARRAY>
 * 1: Antenna and Signal Strength <ARRAY>
 *
 * Return Value:
 * None
 *
 *
 * Public: No
 */

params ["_args", "_result"];
_args params ["_transmitterClass", "_receiverClass", "_entry"];

if (_result isNotEqualTo []) then {
    _result params ["_id", "_signal"];
    TRACE_2("",_id,_signal);

    if (_signal > (_entry select 4)) then {
        _entry set [4, _signal];
        _entry set [5, _id];
    };

    if (count _result > 3) then {
        ACRE_DEBUG_SIGNAL_FILE = _result select 3;
    };
};

private _running = (_entry select 0) - 1;
_entry set [0, _running];

if (_running <= 0) then {
    // Round complete: publish its best antenna pair
    _entry params ["", "", "", "", "_roundSignal", "_roundAntenna"];
    private _Px = 0;
    if (_roundSignal >= -500) then {
        private _realRadioRx = [_receiverClass] call EFUNC(sys_radio,getRadioBaseClassname);
        private _min = getNumber (configFile >> "CfgAcreComponents" >> _realRadioRx >> "sensitivityMin");
        private _max = getNumber (configFile >> "CfgAcreComponents" >> _realRadioRx >> "sensitivityMax");
        _Px = (((_roundSignal - _min) / (_max - _min)) max 0.0) min 1.0;
    };
    TRACE_4("round complete",_transmitterClass,_receiverClass,_roundSignal,_Px);

    _entry set [1, _roundSignal];
    _entry set [2, _roundAntenna];
    _entry set [3, _Px];
    _entry set [4, -992];
    _entry set [5, ""];
};
