#include "script_component.hpp"
/*
 * Author: TRE
 * Ten times a second: tells the server what the RJ-1 of this player shall do once its knobs rest, and draws the panel.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_jamming_fnc_soldierPFH
 *
 * Public: No
 */

private _now = diag_tickTime;
private _jamming = player getVariable [QGVAR(soldierJamming), 0];
private _display = findDisplay SOLDIER_IDD;
if (GVAR(soldierSwitch) == SWITCH_OFF && {_jamming == 0} && {isNull _display}) exitWith {};

// Dropped, lost or dead: whoever finds it gets it switched off
private _carried = alive player && {SOLDIER_ITEM in items player};
if (!_carried) then {
    GVAR(soldierSwitch) = SWITCH_OFF;
    GVAR(soldierSendAt) = -1; // the server stops it by itself
};
if (!isNull _display && {!_carried || {ACRE_IS_SPECTATOR} || {IS_MUTED(player)}}) exitWith { _display closeDisplay 2 };
if (!_carried) exitWith {};

private _band = [GVAR(soldierPreset)] call FUNC(soldierBand);
private _wanted = [0, GVAR(soldierPreset)] select (GVAR(soldierSwitch) == SWITCH_JAM && {_band isNotEqualTo []});
if (_wanted == _jamming) then {
    GVAR(soldierSendAt) = -1;
} else {
    // Also without a click, when the mission repaired the band of this preset
    if (GVAR(soldierSendAt) < 0) then {
        GVAR(soldierSendAt) = _now + 0.4;
        GVAR(soldierTries) = 0;
    };
    if (_now >= GVAR(soldierSendAt) && {GVAR(soldierTries) < 5}) then {
        GVAR(soldierTries) = GVAR(soldierTries) + 1;
        GVAR(soldierSendAt) = _now + 1;
        if (isServer) then {
            [player, _wanted] call FUNC(soldierRequest);
        } else {
            [player, _wanted] remoteExecCall [QFUNC(soldierRequest), SERVER_OWNER];
        };
    };
};
if (isNull _display) exitWith {};

{
    _x params ["_idc", "_picture"];
    private _ctrl = _display displayCtrl _idc;
    if (ctrlText _ctrl != _picture) then { _ctrl ctrlSetText _picture };
} forEach [
    [IDC_SWITCH, format [QPATHTOF(data\rj1_switch_%1_ca.paa), GVAR(soldierSwitch)]],
    [IDC_PRESET, format [QPATHTOF(data\rj1_preset_%1_ca.paa), GVAR(soldierPreset) - 1]]
];
if (GVAR(soldierShown) != GVAR(soldierPreset)) then {
    GVAR(soldierShown) = GVAR(soldierPreset);
    private _text = if (_band isEqualTo []) then { localize LSTRING(soldier_noBand) } else { format ["%1-%2 MHz", _band select 0, _band select 1] };
    (_display displayCtrl 201) ctrlSetTooltip format [localize LSTRING(soldier_presetTooltip), GVAR(soldierPreset), _text];
};

// PWR steady, TX blinks while it jams, FAULT: no usable band in this preset, or the mission has no jamming
private _on = GVAR(soldierSwitch) != SWITCH_OFF;
private _test = _now < GVAR(soldierLampTest);
{
    _x params ["_lit", "_colour"];
    (_display displayCtrl (IDC_LAMP_FIRST + _forEachIndex)) ctrlSetTextColor ([[0, 0, 0, 0], _colour] select (_on && {_test || _lit}));
} forEach [
    [true, [0.35, 1, 0.3, 1]],
    [GVAR(enabled) && {_jamming > 0} && {(_now mod 0.8) < 0.5}, [1, 0.55, 0.1, 1]],
    [false, [1, 0.75, 0.15, 1]],
    [!GVAR(enabled) || {_band isEqualTo []}, [1, 0.2, 0.12, 1]]
];
