#include "script_component.hpp"
/*
 * Author: TRE
 * A received signal judged against a jammed noise floor (see fnc_applyJamming). The noise floor rises from N (the
 * radio's sensitivityMin) to N + J (power sum); the signal is lowered by that rise in dBm, and its quality by as much
 * as the rise lowers the radio's mapping of sensitivityMin..sensitivityMax to 0..1 (so a signal far above
 * sensitivityMax has headroom, and a mission's custom signal function that scales the quality keeps its scaling).
 * tre::propagation::noiseFloorRise in the extension is the same formula.
 *
 * Arguments:
 * 0: Signal: quality 0..1, level dBm <ARRAY>
 * 1: Jamming level at the receiver (dBm) <NUMBER>
 * 2: Receiving radio's [sensitivityMin, sensitivityMax] (dBm) <ARRAY>
 * 3: Range factor of the transmitting radio (fnc_radioRangeFactor) <NUMBER>
 *
 * Return Value:
 * Jammed signal: quality 0..1, level dBm <ARRAY>
 *
 * Example:
 * [[0.8, -94], -80, [-118, -88], 1] call tre_sys_jamming_fnc_jammedSignal
 *
 * Public: No
 */

params ["_signal", "_jamming", "_sensitivity", ["_rangeFactor", 1]];
_signal params ["_Px", "_dBm"];
_sensitivity params ["_min", "_max"];

if (_jamming <= JAM_NONE) exitWith { _signal };

// Range rule of thumb: ground waves fall off with the 4th power of distance, so k times the range is 40 log k dB
_jamming = _jamming - 40 * log (_rangeFactor max 0.01);

private _rise = 10 * log (1 + 10 ^ ((_jamming - _min) / 10));
private _span = (_max - _min) max 1;
private _mapped = { (((_this - _min) / _span) max 0) min 1 };
private _drop = (_dBm call _mapped) - ((_dBm - _rise) call _mapped);

[((_Px - _drop) max 0) min 1, _dBm - _rise]
