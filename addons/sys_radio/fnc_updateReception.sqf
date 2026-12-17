#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Squelch of a receiving radio, called by the radios' handleMultipleTransmissions with the usable transmissions.
 * The squelch opens when the best signal reaches the squelch level and, once open, closes only when the signal has
 * stayed more than RX_SQUELCH_HYSTERESIS dB under it for RX_SQUELCH_HOLD seconds, so a signal near the squelch
 * level does not flicker.
 * The start-of-receive sound plays once per reception: a signal that fades out and comes back during the same
 * transmission is heard again without a new key-up sound, and a fade plays no click. The end of a reception
 * (fnc_endReception) plays the end sound.
 *
 * Arguments:
 * 0: Receiving radio ID <STRING>
 * 1: Usable transmissions, best first, as [unit, transmitting radio ID, [signal quality, signal dBm], ...] <ARRAY>
 * 2: Squelch level (dBm) <NUMBER>
 * 3: Mute the transmissions while the squelch is closed <BOOL> (default: true)
 *
 * Return Value:
 * Transmissions to hear <ARRAY>
 *
 * Example:
 * ["ACRE_PRC343_ID_1", _okRadios, -100] call tre_sys_radio_fnc_updateReception
 *
 * Public: No
 */

params ["_radioId", "_transmissions", "_squelch", ["_muteClosed", true]];

private _open = SCRATCH_GET_DEF(_radioId,"rxSquelchOpen",false);
private _belowSince = SCRATCH_GET_DEF(_radioId,"rxSquelchBelowSince",-1);

private _signalDbm = -1e10;
if (_transmissions isNotEqualTo []) then {
    private _signal = ((_transmissions select 0) select 2) param [1, -1e10];
    if (_signal isEqualType 0) then {
        _signalDbm = _signal;
    };
};

private _closeLevel = [_squelch, _squelch - RX_SQUELCH_HYSTERESIS] select _open;
if (_signalDbm >= _closeLevel) then {
    _belowSince = -1;
    if (!_open) then {
        _open = true;
        if (!SCRATCH_GET_DEF(_radioId,"rxStarted",false)) then {
            SCRATCH_SET(_radioId,"rxStarted",true);
            private _volume = [_radioId, "getVolume"] call EFUNC(sys_data,dataEvent);
            [_radioId, [_radioId] call FUNC(receiveStartSound), [0, 0, 0], [0, 1, 0], _volume] call FUNC(playRadioSound);
        };
    };
} else {
    if (_open) then {
        if (_belowSince < 0) then {
            _belowSince = diag_tickTime;
        };
        if (diag_tickTime - _belowSince >= RX_SQUELCH_HOLD) then {
            _open = false;
            _belowSince = -1;
        };
    };
};

SCRATCH_SET(_radioId,"rxSquelchOpen",_open);
SCRATCH_SET(_radioId,"rxSquelchBelowSince",_belowSince);

if (_open) then {
    // Transmissions heard in this reception: the reception ends with the last of them (fnc_endReception)
    private _heard = SCRATCH_GET_DEF(_radioId,"rxHeard",[]);
    {
        _heard pushBackUnique (_x select 1);
    } forEach _transmissions;
    SCRATCH_SET(_radioId,"rxHeard",_heard);
};

[[], _transmissions] select (_open || {!_muteClosed})
