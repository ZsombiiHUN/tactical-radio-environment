#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Physical event getExternalAudioPosition: where the loudspeaker is (the carrier's shoulder, or the radio object).
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Position ASL <ARRAY>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getExternalAudioPosition"] call tre_sys_data_fnc_physicalEvent
 *
 * Public: No
 */

params ["_radioId"];

private _object = [_radioId] call EFUNC(sys_radio,getRadioObject);
private _position = getPosASL _object;
if (_object isKindOf "Man") then {
    _position = AGLToASL (_object modelToWorld (_object selectionPosition "RightShoulder"));
};
_position
