#include "script_component.hpp"
/*
 * Author: TRE
 * Adds a radio jammer. Receivers near it pick up its signal through the same propagation model as radio signals
 * (distance, terrain, buildings and trees count): it raises their noise floor, so analog channels fill with hiss
 * until voices are lost (an analog radio near a strong jammer hisses even with nobody talking), and digital
 * (encrypted) channels stay clean, then drop out. Radios tuned outside the jammer's band are not affected.
 *
 * A barrage jammer spreads its power over its band: a wider band jams each channel less. The default, a 2 kW tower
 * jammer over 30-88 MHz, leaves a handheld a link only while the other station is closer than about 0.2 times the
 * listener's distance to the jammer (0.35 for a manpack, 0.6 for a vehicle radio), up to the cut-off distance
 * (server setting, 5 km).
 *
 * Jamming acts on the listener. Sides in the unaffected list are not jammed (unless the server setting makes jamming
 * affect everyone). A destroyed jammer is off; a deleted one is forgotten.
 *
 * Arguments:
 * 0: Object the jammer is on: a vehicle, a unit carrying it, a radio tower or any object <OBJECT>
 * 1: Transmit power (W) <NUMBER> (default: 2000)
 * 2: Band [lowest, highest] (MHz) <ARRAY> (default: [30, 88])
 * 3: Sides it does not affect, or -1 for the side of the object's crew or carrier (none if empty) <ARRAY, NUMBER> (default: -1)
 * 4: Global: on every machine, joining players included (true), or only on this machine (false) <BOOL> (default: true)
 * 5: Antenna height above the top of the object (m), -1 for 1 m <NUMBER> (default: -1)
 * 6: On <BOOL> (default: true)
 *
 * Return Value:
 * Jammer ID, "" on bad arguments <STRING>
 *
 * Example:
 * [tower1] call tre_api_fnc_addJammer
 * [ewTruck, 500, [30, 512], [west]] call tre_api_fnc_addJammer
 * [nearestTower, 2000, [30, 88], [resistance], false] call tre_api_fnc_addJammer
 *
 * Public: Yes
 */

_this call EFUNC(sys_jamming,addJammer)
