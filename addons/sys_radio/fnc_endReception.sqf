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
 * 2: Receiver key, see fnc_filterTransmissions <STRING> (default: radio ID)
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
private _receiver = _this param [2, _radioId];

private _current = SCRATCH_GET_DEF(_receiver,"currentTransmissions",[]);
_current = _current - [_txId];
SCRATCH_SET(_receiver,"currentTransmissions",_current);

private _heard = SCRATCH_GET_DEF(_receiver,"rxHeard",[]);
private _wasHeard = _txId in _heard;
_heard = _heard - [_txId];
SCRATCH_SET(_receiver,"rxHeard",_heard);

private _noneLeft = _current isEqualTo [];
if (_noneLeft || {_wasHeard && {_heard isEqualTo []}}) then {
    if (SCRATCH_GET_DEF(_receiver,"rxStarted",false) && {SCRATCH_GET_DEF(_receiver,"rxSquelchOpen",false)}
        && {!SCRATCH_GET_DEF(_radioId,"PTTDown",false)}) then {
        private _audio = if (_receiver == _radioId) then {[]} else {
            SCRATCH_GET_DEF(_receiver,"rxAudio",[])
        };
        private _volume = if (_audio isEqualTo []) then {
            [_radioId, "getVolume"] call EFUNC(sys_data,dataEvent)
        } else {_audio select 0};
        [_radioId, _volume, _audio] call FUNC(playReceiveEndSound);
    };
    [_receiver, false] call FUNC(resetReception);
};

_noneLeft
