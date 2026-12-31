#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Disconnects the ground spike antenna and re-connects the default radio antenna. Server Event.
 *
 * Arguments:
 * 0: Ground Spike Antenna (could be null) <OBJECT>
 * 1: Unit that disconnects the antenna, objNull if nobody did (e.g. too far away) <OBJECT>
 * 2: RadioID <STRING> (default: "")
 * 3: Unit that connected the antenna <OBJECT> (default: the one saved on the antenna)
 *
 * Return Value:
 * None
 *
 * Example:
 * [gsa, acre_player] call tre_sys_gsa_fnc_disconnectServer
 *
 * Public: No
 */

params ["_gsa", ["_unit", objNull], ["_radioId", ""], ["_connectedUnit", objNull]];

private _success = false;

if (_radioId == "") then {
    _radioId = _gsa getVariable [QGVAR(connectedRadio), ""];
};
if (_radioId isEqualTo "") exitWith {
    ERROR_2("Empty unique radio ID %1:%2",_gsa,_unit);
    _success
};

private _fnc_removePFEH = {
    private _pfh = [GVAR(gsaPFH), _radioId] call CBA_fnc_hashGet;
    if (!isNil "_pfh") then {
        [_pfh] call CBA_fnc_removePerFrameHandler;
        [GVAR(gsaPFH), _radioId, nil] call CBA_fnc_hashSet;
    };
};

// Stays objNull if the unit is gone, e.g. the player left: the antenna still has to be free for others then
if (isNull _connectedUnit) then {
    _connectedUnit = _gsa getVariable [QGVAR(connectedUnit), objNull];
};

private _parentComponentClass = configFile >> "CfgAcreComponents" >> BASE_CLASS_CONFIG(_radioId);
{
    _x params ["", "_component"];

    private _componentType = getNumber (configFile >> "CfgAcreComponents" >> _component >> "type");
    if (_componentType == ACRE_COMPONENT_ANTENNA) then {
        _success = [_radioId, 0, _component, HASH_CREATE, true] call EFUNC(sys_components,attachSimpleComponent);
        if (_success) exitWith {
            _gsa setVariable [QGVAR(connectedRadio), "", true];
            _gsa setVariable [QGVAR(connectedUnit), objNull, true];
            [_radioId, "setState", ["externalAntennaConnected", [false, objNull]]] call EFUNC(sys_data,dataEvent);

            call _fnc_removePFEH;

            if (!isNull _connectedUnit) then {
                [QGVAR(notifyPlayer), [localize LSTRING(disconnected)], _connectedUnit] call CBA_fnc_targetEvent;
                [QEGVAR(sys_core,handleConnectorRopeEvent), [false], _connectedUnit] call CBA_fnc_targetEvent;
            };

            // Somebody else disconnected the antenna. Their own cable, if they have one, belongs to another antenna
            if (!isNull _unit && {_connectedUnit != _unit}) then {
                private _text = if (isNull _connectedUnit) then {
                    localize LSTRING(disconnected)
                } else {
                    format [localize LSTRING(disconnectedUnit), name _connectedUnit]
                };
                [QGVAR(notifyPlayer), [_text], _unit] call CBA_fnc_targetEvent;
            };
        };
    };
} forEach (getArray (_parentComponentClass >> "defaultComponents"));
