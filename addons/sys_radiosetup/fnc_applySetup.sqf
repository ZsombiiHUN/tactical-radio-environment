#include "script_component.hpp"
/*
 * Author: TRE
 * Player: sets up the own radios as a Zeus asked (fnc_serverRequest) or as a kept setup says (fnc_applyKept). Waits
 * until the player is alive, out of the arsenal and has an ID for every radio. A newer setup replaces one that waits.
 *
 * Arguments:
 * 0: Rows <ARRAY>
 * 1: Mode: give missing radios, only tune, or replace all <NUMBER>
 * 2: Talk keys in the order of the rows <BOOL>
 * 3: Tell the player <BOOL>
 * 4: Client that wants to know about problems, -1 for nobody <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [[["ACRE_PRC152", 3, 0, -2, "HIGHER"]], 0, true, true, -1] call tre_sys_radiosetup_fnc_applySetup
 *
 * Public: No
 */

if (isRemoteExecuted && {remoteExecutedOwner != SERVER_OWNER} && {isMultiplayer}) exitWith {};
if (!hasInterface) exitWith {};

GVAR(setupCount) = GVAR(setupCount) + 1;
[{
    params ["_count"];
    _count != GVAR(setupCount) || {
        alive player && {acre_player isEqualTo player} && {ACRE_DATA_SYNCED} && {!EGVAR(sys_core,arsenalOpen)} && {[player] call EFUNC(api,isInitialized)}
    }
}, {
    params ["_count", "_arguments"];
    if (_count == GVAR(setupCount)) then {_arguments call FUNC(applyRadios)};
}, [GVAR(setupCount), _this]] call CBA_fnc_waitUntilAndExecute;
nil
