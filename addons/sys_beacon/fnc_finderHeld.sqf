#include "script_component.hpp"
/*
 * Author: TRE
 * Whether the player has the DF-2 in the hands and can use it.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * In the hands <BOOL>
 *
 * Example:
 * [] call tre_sys_beacon_fnc_finderHeld
 *
 * Public: No
 */

currentWeapon player == RECEIVER_WEAPON && {alive player} && {!ACRE_IS_SPECTATOR} && {!IS_MUTED(player)}
