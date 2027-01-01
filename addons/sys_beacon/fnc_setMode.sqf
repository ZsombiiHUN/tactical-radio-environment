#include "script_component.hpp"
// Mouse on the mode knob: left click one step forward, right click one back. Out of OFF only when the button is held
// for KNOB_HOLD seconds, so nobody calls the rescue helicopter by accident.
params ["_button", "_pressed"];
if (!_pressed) exitWith { GVAR(holdUntil) = -1; };
if !(_button in [0, 1]) exitWith {};
if (_button == 0 && {GVAR(mode) == MODE_OFF}) exitWith {
    GVAR(holdUntil) = diag_tickTime + KNOB_HOLD;
};
private _mode = ((GVAR(mode) + ([1, -1] select _button)) max MODE_OFF) min MODE_3BCN;
if (_mode == GVAR(mode)) exitWith {};
[_mode] call FUNC(syncMode);
