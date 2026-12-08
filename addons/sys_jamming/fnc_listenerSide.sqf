#include "script_component.hpp"
/*
 * Author: TRE
 * Side of the listener a receiving radio's jamming is computed for, from the object its antenna is on (sys_components'
 * findAntenna): the local player for the player's own radios (carried, or in the vehicle the player is in), the unit
 * carrying the radio, or the commander of the vehicle it is mounted in. On a dedicated server or headless client there
 * is no player, so AI radios get their own side, not an empty one. The local player is the fallback for an antenna on
 * an object without anyone in it.
 *
 * Arguments:
 * 0: Object the receiving antenna is on <OBJECT>
 *
 * Return Value:
 * Listener's side <SIDE>
 *
 * Example:
 * [player] call tre_sys_jamming_fnc_listenerSide
 *
 * Public: No
 */

params [["_holder", objNull, [objNull]]];

private _player = missionNamespace getVariable ["acre_player", objNull];
if (!isNull _player && {_holder isEqualTo _player || {_holder isEqualTo vehicle _player}}) exitWith {
    side group _player
};

private _unit = [effectiveCommander _holder, _holder] select (_holder isKindOf "CAManBase");
if (isNull _unit) then {
    _unit = _player;
};

side group _unit
