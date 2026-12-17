#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Called by the radios' handleEndTransmission when a transmission stops. When the last transmission heard in the
 * current reception ends while the squelch is still open, plays the end-of-receive sound (squelch tail or click)
 * and resets the reception (fnc_resetReception), so the next transmission plays its start sound again.
 *
 * Arguments:
 * 0: Receiving radio ID <STRING>
 * 1: Transmitting radio ID <STRING>
 *
 * Return Value:
 * No transmissions left on the radio <BOOL>
 *
 * Example:
 * ["ACRE_PRC343_ID_1", "ACRE_PRC343_ID_2"] call tre_sys_radio_fnc_endReception
 *
 * Public: No
 */

params ["_radioId", "_txId"];

private _current = SCRATCH_GET_DEF(_radioId,"currentTransmissions",[]);
_current = _current - [_txId];
SCRATCH_SET(_radioId,"currentTransmissions",_current);

private _heard = SCRATCH_GET_DEF(_radioId,"rxHeard",[]);
private _wasHeard = _txId in _heard;
_heard = _heard - [_txId];
SCRATCH_SET(_radioId,"rxHeard",_heard);

private _noneLeft = _current isEqualTo [];
if (_noneLeft || {_wasHeard && {_heard isEqualTo []}}) then {
    if (SCRATCH_GET_DEF(_radioId,"rxStarted",false) && {SCRATCH_GET_DEF(_radioId,"rxSquelchOpen",false)}
        && {!SCRATCH_GET_DEF(_radioId,"PTTDown",false)}) then {
        private _volume = [_radioId, "getVolume"] call EFUNC(sys_data,dataEvent);
        [_radioId, _volume] call FUNC(playReceiveEndSound);
    };
    [_radioId, false] call FUNC(resetReception);
};

_noneLeft
