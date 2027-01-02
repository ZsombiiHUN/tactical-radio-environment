#include "script_component.hpp"
/*
 * Author: TRE
 * Players a radio setup can go to: no headless clients and no spectators or Zeus cameras without a body.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * Players <ARRAY>
 *
 * Example:
 * [] call tre_sys_radiosetup_fnc_players
 *
 * Public: No
 */

allPlayers select {!(_x isKindOf "HeadlessClient_F") && {(side group _x) != sideLogic}}
