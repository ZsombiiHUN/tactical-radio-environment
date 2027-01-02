#include "script_component.hpp"
/*
 * Author: TRE
 * Zeus module Vehicle Radio: adds a rack with a radio to a vehicle. Asks for the radio.
 *
 * Arguments:
 * 0: Module, placed on a vehicle <OBJECT>
 *
 * Return Value:
 * None
 *
 * Example:
 * [module] call tre_sys_radiosetup_fnc_moduleVehicleRadio
 *
 * Public: No
 */

params ["_logic"];

if (!local _logic) exitWith {};
private _vehicle = [_logic] call FUNC(moduleTarget);
if (isNull _vehicle || {!alive _vehicle} || {!(_vehicle isKindOf "LandVehicle" || {_vehicle isKindOf "Air"} || {_vehicle isKindOf "Ship"})}) exitWith {
    [objNull, LLSTRING(vehicle_place)] call BIS_fnc_showCuratorFeedbackMessage;
};

[{
    params ["_vehicle"];
    private _parent = [findDisplay 312, findDisplay 46] select (isNull findDisplay 312);
    private _display = _parent createDisplay "RscDisplayEmpty";
    if (isNull _display) exitWith {};
    _display setVariable [QGVAR(vehicle), _vehicle];

    private _unit = (safeZoneH / 48) min (safeZoneW / 0.75 / 87);
    private _wide = 0.75 * _unit;
    private _classes = (([] call EFUNC(sys_core,getAllRadios)) select 0) select {getArray (configFile >> "CfgWeapons" >> _x >> "tre_racks") isNotEqualTo []};
    private _height = 3 + 2.2 * count _classes;
    private _left = safeZoneX + (safeZoneW - 32 * _wide) / 2;
    private _top = safeZoneY + (safeZoneH - _height * _unit) / 2;
    private _fnc_add = {
        params ["_type", "_x", "_y", "_w", "_h", "_color", ["_text", ""]];
        private _control = _display ctrlCreate [_type, -1];
        _control ctrlSetPosition [_left + _x * _wide, _top + _y * _unit, _w * _wide, _h * _unit];
        _control ctrlSetBackgroundColor _color;
        _control ctrlSetFontHeight (1.1 * _unit);
        _control ctrlSetText _text;
        _control ctrlCommit 0;
        _control
    };
    ["RscText", 0, 0, 32, _height, COLOR_WINDOW] call _fnc_add;
    ["RscText", 0, 0, 32, 1.9, COLOR_ACCENT, format [LLSTRING(vehicle_title), getText (configOf _vehicle >> "displayName")]] call _fnc_add;
    {
        private _button = ["RscButton", 1, 2.6 + 2.2 * _forEachIndex, 30, 1.9, COLOR_BUTTON, getText (configFile >> "CfgWeapons" >> _x >> "displayName")] call _fnc_add;
        _button setVariable [QGVAR(class), _x];
        _button ctrlAddEventHandler ["ButtonClick", {
            params ["_button"];
            private _display = ctrlParent _button;
            ["vehicle", [_display getVariable QGVAR(vehicle), _button getVariable QGVAR(class)]] call FUNC(sendRequest);
            _display closeDisplay 1;
        }];
    } forEach _classes;
}, [_vehicle]] call CBA_fnc_execNextFrame;
