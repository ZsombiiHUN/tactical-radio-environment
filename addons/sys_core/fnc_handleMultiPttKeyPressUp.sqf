#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Used to handle key up of multiPttKeyPress.
 *
 * Arguments:
 * 0: Radio PTT index, see fnc_handleMultiPttKeyPress <NUMBER> (default: none, releases whatever is keyed)
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * [] call tre_sys_core_fnc_handleMultiPttKeyPressUp
 *
 * Public: No
 */

DFUNC(doHandleMultiPttKeyPressUp) = {
    params ["_args"];
    _args params ["_radioId", "_release"];
    if (_release) then {
        [GVAR(delayReleasePTT_Handle)] call CBA_fnc_removePerFrameHandler;
        GVAR(delayReleasePTT_Handle) = nil;

        if (GVAR(pttKeyDown)) then {
            [_radioid, "handlePTTUp"] call EFUNC(sys_data,transEvent);
            ["stopRadioSpeaking", ","] call EFUNC(sys_rpc,callRemoteProcedure);
            GVAR(pttKeyDown) = false;
            GVAR(pttRadioId) = "";
            ["acre_broadcast"] call EFUNC(sys_list,hideHint);
        };
    } else {
        _args set [1, true];
        _this set [0, _args];
    };
};

// Releasing another key than the one keying a receiver (or a receiver key that did not key) does not stop the
// transmission. [] is a forced release.
if (_this isNotEqualTo [] && {ACRE_ACTIVE_PTTKEY <= PTT_KEY_RECEIVER || {(_this select 0) <= PTT_KEY_RECEIVER}} && {
    ACRE_ACTIVE_PTTKEY != (_this select 0)
}) exitWith {false};

if (ACRE_ACTIVE_PTTKEY != -2) then {
    ACRE_ACTIVE_PTTKEY = -2;
    // Not ACRE_BROADCASTING_RADIOID: any stop message for the radio clears that while the key is still held
    if (GVAR(pttKeyDown)) then {
        GVAR(delayReleasePTT_Handle) = [DFUNC(doHandleMultiPttKeyPressUp), ACRE_PTT_RELEASE_DELAY, [GVAR(pttRadioId), false]] call CBA_fnc_addPerFrameHandler;
    };
};

true
