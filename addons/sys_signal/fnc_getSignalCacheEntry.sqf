#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Returns the signal cache entry of a transmitter/receiver radio pair, creating it if needed.
 * The entry is returned by reference, changes to it are kept. Radio IDs are compared without regard to case.
 *
 * Entry layout:
 * 0: Signal calculations still running <NUMBER>
 * 1: Best signal of the last completed round (dBm) <NUMBER>
 * 2: Antenna pair ID of that best signal <STRING>
 * 3: Signal quality (Px) of that best signal, 0..1 <NUMBER>
 * 4: Best signal of the round in progress (dBm) <NUMBER>
 * 5: Antenna pair ID of the round in progress <STRING>
 *
 * Arguments:
 * 0: Transmitting Radio ID <STRING>
 * 1: Receiving Radio ID <STRING>
 *
 * Return Value:
 * Cache entry <ARRAY>
 *
 * Example:
 * ["ACRE_PRC343_ID_2", "ACRE_PRC343_ID_1"] call tre_sys_signal_fnc_getSignalCacheEntry
 *
 * Public: No
 */

params ["_transmitterClass", "_receiverClass"];
_transmitterClass = toLowerANSI _transmitterClass;
_receiverClass = toLowerANSI _receiverClass;

private _txCache = GVAR(signalCache) get _transmitterClass;
if (isNil "_txCache") then {
    _txCache = createHashMap;
    GVAR(signalCache) set [_transmitterClass, _txCache];
};

private _entry = _txCache get _receiverClass;
if (isNil "_entry") then {
    _entry = [0, -992, "", 0, -992, ""];
    _txCache set [_receiverClass, _entry];
};

_entry
