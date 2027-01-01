#include "script_component.hpp"
/*
 * Author: TRE
 * Opens the panel of the carried RJ-1.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * Opened <BOOL>
 *
 * Example:
 * [] call tre_sys_jamming_fnc_soldierPanel
 *
 * Public: No
 */

if (!hasInterface || {!alive player} || {ACRE_IS_SPECTATOR} || {IS_MUTED(player)} || {!(SOLDIER_ITEM in items player)}
    || {!isNull findDisplay SOLDIER_IDD}) exitWith { false };
if !(createDialog QGVAR(soldierPanel)) exitWith { false };

private _lamp = QPATHTOEF(sys_gui,data\ui\lamp_round_ca.paa);
[
    findDisplay SOLDIER_IDD,
    QPATHTOF(data\rj1_ca.paa),
    [
        [IDC_SWITCH, RJ1_SWITCH_PICTURE, ""],
        [IDC_PRESET, RJ1_PRESET_PICTURE, ""],
        [IDC_LAMP_FIRST, RJ1_PWR, _lamp],
        [IDC_LAMP_FIRST + 1, RJ1_TX, _lamp],
        [IDC_LAMP_FIRST + 2, RJ1_BATT, _lamp],
        [IDC_LAMP_FIRST + 3, RJ1_FAULT, _lamp]
    ],
    [
        [200, RJ1_SWITCH, localize LSTRING(soldier_switchHint), {["switch", _this] call FUNC(soldierTurn)}],
        [201, RJ1_PRESET, "", {["preset", _this] call FUNC(soldierTurn)}]
    ]
] call EFUNC(sys_gui,createDevicePanel);
GVAR(soldierShown) = 0;
[] call FUNC(soldierPFH);

true
