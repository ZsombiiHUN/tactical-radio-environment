#include "script_component.hpp"
/*
 * Author: TRE
 * Opens the panel of the RB-2, or of the DF-2 in the hands. A holstered DF-2 is taken out first.
 *
 * Arguments:
 * 0: RB-2 rescue beacon (true) or DF-2 (false) <BOOL>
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
if (!hasInterface || {!alive player} || {ACRE_IS_SPECTATOR} || {IS_MUTED(player)} || {!isNull (findDisplay PANEL_ID)}) exitWith {false};
if (_tx && {!(BEACON_ITEM in items player)}) exitWith {false};
if (!_tx && {currentWeapon player != RECEIVER_WEAPON}) exitWith {
    // Take it in the hands first
    if (handgunWeapon player == RECEIVER_WEAPON) then { player selectWeapon RECEIVER_WEAPON };
    false
};

if !(createDialog QGVAR(panel)) exitWith {false};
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
    [] call FUNC(showBeacon);
} else {
    [
        _panel,
        QPATHTOF(df2_ca.paa),
        [
            [IDC_VOLUME, DF2_VOLUME_PICTURE, ""],
            [IDC_ATT, DF2_ATT_PICTURE, ""],
            [IDC_BATTERY, DF2_BATTERY, QPATHTOEF(sys_gui,data\ui\lamp_round_ca.paa)]
        ],
        [
            [200, DF2_VOLUME, localize LSTRING(volumeHint), {if (_this select 1) then { ["volume", [1, -1] select (_this select 0 == 1)] call FUNC(button) }}],
            [201, DF2_ATT, localize LSTRING(attHint), {if (_this select 1) then { ["att", [1, -1] select (_this select 0 == 1)] call FUNC(button) }}],
            [202, DF2_MODE, localize LSTRING(modeHint), {if (_this select 1) then { ["mode"] call FUNC(button) }}],
            [203, DF2_MHZ, localize LSTRING(mhzHint), {if (_this select 1) then { ["mhz"] call FUNC(button) }}],
            [204, DF2_LT, localize LSTRING(lampHint), {if (_this select 1) then { ["lamp"] call FUNC(button) }}]
        ]
    ] call EFUNC(sys_gui,createDevicePanel);
    (ctrlPosition (_panel displayCtrl 100)) params ["_x", "_y", "_w", "_h"];
    DF2_SCREEN params ["_left", "_top", "_width", "_height"];
    [_panel, _x + _left * _w, _y + _top * _h, _width * _w, _height * _h] call FUNC(drawScreen);
    [] call FUNC(finderPFH);
};
true
