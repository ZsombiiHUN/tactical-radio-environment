#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * This function is used to check the conditions to mute the local player to prevent the local player from chatting.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_core_fnc_aliveMonitor
 *
 * Public: No
 */

GVAR(oldMute) = 0;
GVAR(waitTime) = diag_tickTime + 3;
[{
    private _isMuted = 0;
    if (IS_MUTED(acre_player)) then {
        _isMuted = 1;
    };
    // Muted (e.g. knocked unconscious) while holding a talk key: let go of it, the radio, intercom or Zeus
    // camera would stay keyed otherwise
    if (_isMuted == 1 && {GVAR(oldMute) == 0}) then {
        if (alive acre_player) then {
            [localize LSTRING(mutedUnconscious)] call FUNC(radioHint);
        };
        if (ACRE_ACTIVE_PTTKEY != -2) then {
            [] call FUNC(handleMultiPttKeyPressUp);
        };
        if (acre_player getVariable [QEGVAR(sys_intercom,intercomPTT), false]) then {
            [0] call EFUNC(sys_intercom,handlePttKeyPressUp); // ACTION_INTERCOM_PTT
        };
        if (EGVAR(sys_intercom,broadcastKey)) then {
            [1] call EFUNC(sys_intercom,handlePttKeyPressUp); // ACTION_BROADCAST
        };
        if (!isNil QEGVAR(sys_zeus,speakFromZeusHandle)) then {
            call EFUNC(sys_zeus,handleZeusSpeakPressUp);
        };
    };
    // Radio access can be revoked while direct speech is still allowed.
    if (_isMuted == 0 && {GVAR(pttKeyDown)} && {ACRE_ACTIVE_PTTKEY != -2}) then {
        private _blockedReason = [acre_player] call FUNC(radioBlockedReason);
        if (_blockedReason != "") then {
            [] call FUNC(handleMultiPttKeyPressUp);
            if (_blockedReason == "disabled") then {
                [localize LSTRING(mutedRadio)] call FUNC(radioHint);
            } else {
                [localize ([ELSTRING(sys_radio,noTransmitRestrained), ELSTRING(sys_radio,noTransmitUnderwater)] select (_blockedReason == "underwater"))] call FUNC(radioHint);
            };
        };
    };
    if ((_isMuted != GVAR(oldMute)) || {diag_tickTime > GVAR(waitTime)}) then {
        GVAR(waitTime) = diag_tickTime + 3;
        ["localMute", (str _isMuted)] call EFUNC(sys_rpc,callRemoteProcedure);
    };

    GVAR(oldMute) = _isMuted;
}, 0, []] call CBA_fnc_addPerFrameHandler;
true
