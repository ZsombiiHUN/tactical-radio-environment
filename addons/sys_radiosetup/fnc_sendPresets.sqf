#include "script_component.hpp"
/*
 * Author: TRE
 * Player: tells a Zeus which preset each kind of radio uses here. A side or a mission can use other presets than the Zeus,
 * and new radios get those of the player who carries them.
 *
 * Arguments:
 * 0: Client of the Zeus <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [3] call tre_sys_radiosetup_fnc_sendPresets
 *
 * Public: No
 */

params [["_zeus", -1, [0]]];

if (isRemoteExecuted && {remoteExecutedOwner != SERVER_OWNER} && {isMultiplayer}) exitWith {};
if (!hasInterface) exitWith {};

private _presets = (([] call EFUNC(sys_core,getAllRadios)) select 0) apply {[_x, [_x] call EFUNC(sys_data,getRadioPresetName)]};
[side group player, _presets] remoteExecCall [QFUNC(takePresets), _zeus];
nil
