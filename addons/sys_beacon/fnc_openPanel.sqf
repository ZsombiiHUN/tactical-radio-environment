#include "script_component.hpp"
/*
 * Author: TRE
 * Opens the panel of a carried device.
 *
 * Arguments:
 * 0: RB-2 rescue beacon (true) or DF-2 homing receiver (false) <BOOL>
 *
 * Return Value:
 * Opened <BOOL>
 *
 * Example:
 * [true] call tre_sys_beacon_fnc_openPanel
 *
 * Public: No
 */

params ["_tx"];
if (!hasInterface || {!alive player} || {ACRE_IS_SPECTATOR} || {IS_MUTED(player)}
    || {!(([RECEIVER_ITEM, BEACON_ITEM] select _tx) in items player)}
    || {!isNull (findDisplay PANEL_ID)}) exitWith {false};

if !(createDialog QGVAR(panel)) exitWith {false};
DF_LAYER cutText ["", "PLAIN"];
private _panel = findDisplay PANEL_ID;
_panel setVariable [QGVAR(tx), _tx];
_panel setVariable [QGVAR(unit), player];
if (_tx) then {
    [
        _panel,
        QPATHTOF(rb2_ca.paa),
        [
            [IDC_KNOB, RB2_KNOB_PICTURE, ""],
            [IDC_LAMP, RB2_LAMP, QPATHTOEF(sys_gui,data\ui\lamp_window_ca.paa)]
        ],
        [
            [200, RB2_KNOB, localize LSTRING(knobHint), {_this call FUNC(setMode)}],
            [201, RB2_TEST, localize LSTRING(testHint), {if (_this select 1) then { ["test"] call FUNC(button) }}]
        ]
    ] call EFUNC(sys_gui,createDevicePanel);
} else {
    [_panel, true] call FUNC(drawPanel);
};
[] call FUNC(showMeter);
true
