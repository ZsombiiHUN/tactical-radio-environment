#include "script_component.hpp"
/*
 * Author: TRE
 * Lowers a received signal by the jamming at the receiver (called by sys_signal's getSignal after the core or the
 * mission's custom signal function, so custom signal functions and jamming stack).
 *
 * Jamming raises the receiver's noise floor from N (the radio's sensitivityMin) to N' = N + J (power sum). Judging
 * the signal against N' instead of N is the same as lowering it by the rise N' - N, in dBm (so the radio's squelch
 * closes on a jammed transmission) and in signal quality, which maps sensitivityMin..sensitivityMax to 0..1 (so the
 * radio sound gets noisy or, digital, drops out). The jammer's level is adjusted by the transmitting radio's range
 * setting (fnc_radioRangeFactor).
 *
 * Arguments:
 * 0: Signal arguments: frequency, power, receiving radio ID, transmitting radio ID <ARRAY>
 * 1: Signal: quality 0..1, level dBm <ARRAY>
 *
 * Return Value:
 * Jammed signal: quality 0..1, level dBm <ARRAY>
 *
 * Example:
 * [[45.5, 5000, "ACRE_PRC152_ID_1", "ACRE_PRC152_ID_2"], [0.8, -95]] call tre_sys_jamming_fnc_applyJamming
 *
 * Public: No
 */

params ["_args", "_signal"];
if (isNil "_signal") exitWith { nil };
_args params ["_f", "", "_receiverClass", "_transmitterClass"];

if (!GVAR(enabled) || {!(_signal isEqualTypeArray [0, 0])}) exitWith { _signal };
_signal params ["_Px", "_dBm"];
// Not computed yet (the -992 placeholder is how the radios see that), or no signal at all
if (_dBm < -500) exitWith { _signal };

private _jamming = [_receiverClass, _f] call FUNC(getJamming);
if (_jamming <= JAM_NONE) exitWith { _signal };

if (isNil QGVAR(sensitivities)) then {
    GVAR(sensitivities) = createHashMap;
};
private _baseClass = [_receiverClass] call EFUNC(sys_radio,getRadioBaseClassname);
private _sensitivity = GVAR(sensitivities) get _baseClass;
if (isNil "_sensitivity") then {
    private _config = configFile >> "CfgAcreComponents" >> _baseClass;
    _sensitivity = [getNumber (_config >> "sensitivityMin"), getNumber (_config >> "sensitivityMax")];
    GVAR(sensitivities) set [_baseClass, _sensitivity];
};
[_signal, _jamming, _sensitivity, [_transmitterClass] call FUNC(radioRangeFactor)] call FUNC(jammedSignal)
