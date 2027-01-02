#include "script_component.hpp"
/*
 * Author: TRE
 * Player: answers the radio check of a Zeus.
 *
 * Arguments:
 * 0: Client of the Zeus <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [3] call tre_sys_radiosetup_fnc_sendCheck
 *
 * Public: No
 */

params [["_zeus", -1, [0]]];

if (isRemoteExecuted && {remoteExecutedOwner != SERVER_OWNER} && {isMultiplayer}) exitWith {};
if (!hasInterface) exitWith {};

private _keys = [] call EFUNC(api,getMultiPushToTalkAssignment);
private _radios = CARRIED_RADIOS(player) apply {
    [
        [_x] call FUNC(radioText),
        ([_x, "getOnOffState"] call EFUNC(sys_data,dataEvent)) isEqualTo 1,
        [_x, "getVolume"] call EFUNC(sys_data,dataEvent),
        (_keys find _x) + 1
    ]
};
private _state = [
    [] call EFUNC(api,isVOIPConnected),
    EGVAR(sys_core,lowered),
    ACRE_IS_SPECTATOR,
    [player] call EFUNC(sys_core,radioBlockedReason),
    [player] call EFUNC(api,isInitialized)
];
[false, player, _radios, _state] remoteExecCall [QFUNC(showCheck), _zeus];
nil
