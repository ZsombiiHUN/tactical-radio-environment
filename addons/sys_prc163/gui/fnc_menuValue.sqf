#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * The stored value of a menu field.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Field <STRING>
 * 2: Receiver <ARRAY>
 * 3: Preset (zero-based) <NUMBER>
 *
 * Return Value:
 * Value <ANY>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "power", [0,1,0,0,0], 0] call tre_sys_prc163_fnc_menuValue
 *
 * Public: No
 */

params ["_radioId", "_field", "_receiver", "_preset"];

switch (_field) do {
    case "ear": {_receiver select RX_EAR};
    case "speaker": {[_radioId, "isExternalAudio"] call EFUNC(sys_data,dataEvent)};
    case "light": {PANEL_STATE(_radioId,"panelLight",LIGHT_DEFAULT)};
    case "clock": {PANEL_STATE(_radioId,"panelZulu",false)};
    case "lock": {false};
    default {
        private _data = [_radioId, "getChannelData", _preset] call EFUNC(sys_data,dataEvent);
        HASH_GET(_data,_field)
    };
}
