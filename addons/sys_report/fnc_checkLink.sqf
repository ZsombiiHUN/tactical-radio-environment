#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Why the player hears a transmission on one of their radios, or does not. Whether it is heard comes from the
 * receiving radio itself (its list of heard transmissions), the reason from comparing both radios.
 *
 * Arguments:
 * 0: Talker <OBJECT>
 * 1: Transmitting radio ID <STRING>
 * 2: Transmitting channel from fnc_readChannel <ARRAY>
 * 3: Receiving radio from fnc_updateReceivers <ARRAY>
 *
 * Return Value:
 * [rank (the lower, the closer to being heard), code (see fnc_explain), signal (dBm, 0 for none),
 *  receiving channel] <ARRAY>
 *
 * Example:
 * [cursorObject, "ACRE_PRC152_ID_1", _tx, tre_sys_report_receivers select 0] call tre_sys_report_fnc_checkLink
 *
 * Public: No
 */

params ["_unit", "_txId", "_tx", "_receiver"];
_receiver params ["_rxId", "_channels", "_on", "_volume", "_keys"];

if (_channels isEqualTo [] || {_tx isEqualTo []}) exitWith { [90, "noChannel", 0, []] };

// The receiver's channel this transmission belongs to
private _mode = _tx select CHANNEL_MODE;
private _frequency = _tx select CHANNEL_FREQUENCY;
private _index = _channels findIf { (_x select CHANNEL_FREQUENCY) == _frequency && {(_x select CHANNEL_MODE) == _mode} };
private _rx = _channels select (_index max 0);

// What the receive loop got: only filled while someone transmits to one of the player's radios
private _sources = [];
if (_unit in EGVAR(sys_core,keyedMicRadios)) then {
    EGVAR(sys_core,previousSortedParams) params ["_radios", "_allSources"];
    private _radioIndex = _radios find _rxId;
    if (_radioIndex >= 0) then { _sources = _allSources select _radioIndex; };
};
private _reached = _sources findIf { (_x select 1) == _txId };

if (_reached < 0) exitWith {
    if (_index < 0) exitWith {
        if ((_rx select CHANNEL_MODE) != _mode) exitWith { [80, "mode", 0, _rx] };
        [70, "frequency", 0, _rx]
    };
    if (!_on) exitWith { [60, "off", 0, _rx] };
    if (IS_MUTED(_unit) || {([_unit] call EFUNC(sys_core,radioBlockedReason)) != ""}) exitWith { [50, "senderBlocked", 0, _rx] };
    if (([acre_player] call EFUNC(sys_core,radioBlockedReason)) == "underwater") exitWith { [50, "underwater", 0, _rx] };
    [40, "notProcessed", 0, _rx]
};

((_sources select _reached) select 2) params ["", "_dbm"];
if (_dbm <= -992 && {_dbm > -1000}) exitWith { [30, "calculating", 0, _rx] };
if (_rxId == ACRE_BROADCASTING_RADIOID && {!EGVAR(sys_core,fullDuplex)}) exitWith { [20, "busy", _dbm, _rx] };

private _heard = EGVAR(sys_core,fullDuplex) || {
    _keys findIf {
        (SCRATCH_GET_DEF(_x,"currentTransmissionRadioCache",[])) findIf { (_x select 1) == _txId } >= 0
    } >= 0
};
if (_heard) exitWith {
    if (_volume <= 0 || {EGVAR(sys_core,globalVolume) <= 0}) exitWith { [1, "volume", _dbm, _rx] };
    [0, "heard", _dbm, _rx]
};

private _different = {
    params ["_field"];
    private _a = _tx select _field;
    private _b = _rx select _field;
    _a isNotEqualTo NO_VALUE && {_b isNotEqualTo NO_VALUE} && {_a isNotEqualTo _b}
};
if ([CHANNEL_MODULATION] call _different) exitWith { [15, "modulation", _dbm, _rx] };
if ([CHANNEL_ENCRYPTED] call _different) exitWith { [14, "encryption", _dbm, _rx] };
if (_tx select CHANNEL_ENCRYPTED) then {
    if ([CHANNEL_KEY] call _different || {[CHANNEL_RATE] call _different}) exitWith { [13, "key", _dbm, _rx] };
    [[2, "weak", _dbm, _rx], [3, "interference", _dbm, _rx]] select (count _sources > 1 && {EGVAR(sys_core,interference)})
} else {
    private _txTone = _tx select CHANNEL_TONE;
    private _rxTone = _rx select CHANNEL_TONE;
    if (_rxTone > 0 && {_txTone >= 0} && {_txTone != _rxTone}) exitWith { [12, "tone", _dbm, _rx] };
    [[2, "weak", _dbm, _rx], [3, "interference", _dbm, _rx]] select (count _sources > 1 && {EGVAR(sys_core,interference)})
}
