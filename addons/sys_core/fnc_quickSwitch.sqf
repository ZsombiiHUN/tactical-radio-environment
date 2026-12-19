#include "script_component.hpp"
#include "\a3\ui_f\hpp\defineDIKCodes.inc"
params ["_pressed"];
disableSerialization;
private _display = findDisplay 46;
if (!_pressed) exitWith {
    if (!isNil QGVAR(quickHandlers)) then {
        _display displayRemoveEventHandler ["MouseZChanged", GVAR(quickHandlers) select 0];
        _display displayRemoveEventHandler ["KeyDown", GVAR(quickHandlers) select 1];
        GVAR(quickHandlers) = nil;
    };
    true
};
if (dialog || {ACRE_IS_SPECTATOR} || {GVAR(pttKeyDown)} || {ACRE_ACTIVE_RADIO == ""} || {isNull _display}) exitWith {false};
if (!isNil QGVAR(quickHandlers)) exitWith {true};
private _wheel = _display displayAddEventHandler ["MouseZChanged", {
    if (dialog || {GVAR(pttKeyDown)} || {ACRE_IS_SPECTATOR}) exitWith {false};
    [[1, -1] select ((_this select 1) > 0)] call EFUNC(sys_list,cycleRadios);
    true
}];
private _keys = _display displayAddEventHandler ["KeyDown", {
    if (dialog || {GVAR(pttKeyDown)} || {ACRE_IS_SPECTATOR} || {ACRE_ACTIVE_RADIO == ""}) exitWith {false};
    switch (_this select 1) do {
        case DIK_UPARROW: {[1] call FUNC(switchChannelFast)};
        case DIK_DOWNARROW: {[-1] call FUNC(switchChannelFast)};
        case DIK_LEFTARROW: {[-1] call FUNC(switchRadioEar)};
        case DIK_RIGHTARROW: {[1] call FUNC(switchRadioEar)};
        case DIK_HOME: {[0] call FUNC(switchRadioEar)};
        default {false};
    }
}];
GVAR(quickHandlers) = [_wheel, _keys];
true
