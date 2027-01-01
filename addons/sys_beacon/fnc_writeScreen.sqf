#include "script_component.hpp"
// Text on the screen of the DF-2. Centred in a control wider and higher than itself, because the game cuts letters at the
// edge, and moved so that every letter sits on the pixels of the display.
params ["_ctrl", "_text", ["_x", -1]];
(_ctrl getVariable QGVAR(place)) params ["_place", "_y", "_align", "_scale"];
if (_x < 0) then { _x = _place };
if ([_text, _x] isEqualTo (_ctrl getVariable [QGVAR(written), []])) exitWith {};
_ctrl setVariable [QGVAR(written), [_text, _x]];
_ctrl ctrlSetText _text;
((ctrlParent _ctrl) getVariable QGVAR(screen)) params ["_left", "_top", "_dotW", "_dotH"];
private _width = 6 * _scale * count _text;
private _from = _x - ([0, floor ((_width - _scale) / 2), _width - _scale] select _align) - 12;
_ctrl ctrlSetPosition [_left + _from * _dotW, _top + (_y - 6 * _scale) * _dotH, (_width + 24) * _dotW, 18 * _scale * _dotH];
_ctrl ctrlCommit 0;
