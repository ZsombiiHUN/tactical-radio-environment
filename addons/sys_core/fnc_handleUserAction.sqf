#include "script_component.hpp"
/*
 * Author: Zsombi
 * Handles a native Arma 3 action (CfgUserActions) by running the code of the CBA keybind with the same purpose.
 * A press does nothing outside a mission, in the pause menu, in the arsenal and while typing, and does not open a panel
 * over a dialog of the game or another mod. A release always runs the release code of a press that was handled, so a
 * transmission cannot get stuck.
 *
 * Arguments:
 * 0: Name of the CBA keybind <STRING>
 * 1: Pressed (true) or released (false) <BOOL>
 * 2: String key of the part after "TRE" in the CBA addon name, empty for "TRE" <STRING> (default: "")
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * ["AltPTTKey1", true] call tre_sys_core_fnc_handleUserAction
 *
 * Public: No
 */

#define CT_EDIT 2
#define IDD_MAIN_MAP 12

params ["_action", "_pressed", ["_category", ""]];

private _display = findDisplay 46;
private _keyArguments = [_display, 0, false, false, false]; // As from a key event

if (!_pressed) exitWith {
    private _upCode = GVAR(heldUserActions) deleteAt _action;
    if (isNil "_upCode") exitWith {false};
    _keyArguments call _upCode;
    true
};

if (isNull _display || {GVAR(arsenalOpen)} || {_action in GVAR(heldUserActions)}) exitWith {false};

// Pause menu (singleplayer and multiplayer), chat
if ([49, 24] findIf {!isNull (findDisplay _x)} != -1) exitWith {false};

// Typing in a text field of any other interface, such as the map or Zeus. A text field keeps the focus when its display
// is hidden: leave out the closed map and the displays behind the mission, such as the Eden editor during a preview
private _displays = allDisplays select [(allDisplays find _display) + 1];
if (_displays findIf {ctrlType (focusedCtrl _x) == CT_EDIT && {visibleMap || {ctrlIDD _x != IDD_MAIN_MAP}}} != -1) exitWith {false};

// Do not open a panel over a dialog of the game or another mod, or close that dialog. The CBA keybinds do not run there
if (
    dialog
    && {_action in ["OpenRadio", QEGVAR(sys_intercom,openGui)]}
    && {EGVAR(sys_radio,currentRadioDialog) == ""}
    && {!EGVAR(sys_intercom,guiOpened)}
) exitWith {false};

private _addon = ["TRE", format ["TRE %1", localize _category]] select (_category != "");
private _keybind = [_addon, _action] call CBA_fnc_getKeybind;
if (isNil "_keybind") exitWith {
    WARNING_2("No keybind %1 in %2 for the native action",_action,_addon);
    false
};

GVAR(heldUserActions) set [_action, _keybind select 4];
_keyArguments call (_keybind select 3);

true
