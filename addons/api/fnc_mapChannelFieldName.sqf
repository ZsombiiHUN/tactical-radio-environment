#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Used to get the correct channel field name for a particular radio type. As the field names can differ between radio IDs.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Field Name <STRING>
 *
 * Return Value:
 * Field name <STRING>
 *
 * Example:
 * ["ACRE_PRC148_ID_1","description"] call tre_api_fnc_mapChannelFieldName;
 *
 * Public: No
 */

params [
    ["_radioId", "", [""]],
    ["_fieldName", "", [""]]
];

private _baseRadio = [_radioId] call FUNC(getBaseRadio);
TRACE_1("",_baseRadio);
// The channel name field of the radio (CfgWeapons tre_channelNameField): "name", "label" and "description" all
// mean it
private _nameField = getText (configFile >> "CfgWeapons" >> _baseRadio >> "tre_channelNameField");
if (_nameField != "" && {_fieldName in ["name", "label", "description"]}) then {
    _fieldName = _nameField;
};

_fieldName
