#include "script_component.hpp"
/*
 * Author: TRE
 * Per-frame handler while the Virtual Arsenal (BIS_fnc_arsenal) is open: gives the radios in its visible item lists a
 * tooltip with their stats. The arsenal refills its lists as the player clicks around, so this runs every
 * VANILLA_TOOLTIP_INTERVAL seconds; it stops itself when the arsenal closes.
 *
 * Arguments:
 * 0: Arguments <ARRAY>
 *  0: Virtual Arsenal display <DISPLAY>
 * 1: Per-frame handler ID <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [[_display], _handle] call tre_arsenal_fnc_vanillaArsenalTooltips
 *
 * Public: No
 */

params ["_args", "_handle"];
_args params ["_display"];

if (isNull _display) exitWith {
    [_handle] call CBA_fnc_removePerFrameHandler;
    if (GVAR(vanillaTooltipHandle) == _handle) then {
        GVAR(vanillaTooltipHandle) = -1;
    };
};

{
    private _control = _x;
    if (ctrlShown _control) then {
        switch (ctrlType _control) do {
            case CT_LISTBOX: {
                for "_row" from 0 to (lbSize _control - 1) do {
                    private _tooltip = [_control lbData _row] call FUNC(radioTooltip);
                    if (_tooltip != "") then {
                        _control lbSetTooltip [_row, _tooltip];
                    };
                };
            };
            case CT_LISTNBOX: {
                for "_row" from 0 to ((lnbSize _control) select 0) - 1 do {
                    private _tooltip = [_control lnbData [_row, 0]] call FUNC(radioTooltip);
                    if (_tooltip != "") then {
                        _control lbSetTooltip [_row, _tooltip];
                    };
                };
            };
        };
    };
} forEach allControls _display;
