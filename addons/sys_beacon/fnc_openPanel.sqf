#include "script_component.hpp"
// true for the rescue beacon, false for the homing receiver.
params ["_tx"];
if (!hasInterface || {!alive player} || {ACRE_IS_SPECTATOR} || {IS_MUTED(player)}
    || {!(([RECEIVER_ITEM, BEACON_ITEM] select _tx) in items player)}
    || {!isNull (findDisplay PANEL_ID)}) exitWith {false};

if !(createDialog QGVAR(panel)) exitWith {false};
DF_LAYER cutText ["", "PLAIN"];
private _panel = findDisplay PANEL_ID;
_panel setVariable [QGVAR(tx), _tx];
_panel setVariable [QGVAR(unit), player];
[_panel, _tx, true] call FUNC(drawPanel);
[] call FUNC(showMeter);
true
