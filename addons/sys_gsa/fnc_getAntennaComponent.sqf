#include "script_component.hpp"
/*
 * Author: TRE Team
 * Returns the antenna component of a ground spike antenna or mast that fits the connector of a radio. Radios only accept
 * components with their own connector type, so antennas for several types list the others in componentVariants[].
 *
 * Arguments:
 * 0: Ground spike antenna <OBJECT>
 * 1: Unique Radio ID <STRING>
 *
 * Return Value:
 * Component class name, the antenna's componentName if none fits <STRING>
 *
 * Example:
 * [cursorTarget, "acre_prc152_id_1"] call tre_sys_gsa_fnc_getAntennaComponent
 *
 * Public: No
 */

params ["_gsa", "_radioId"];

private _config = configOf _gsa >> "AcreComponents";
private _default = getText (_config >> "componentName");
private _components = configFile >> "CfgAcreComponents";
private _connectors = getArray (_components >> BASE_CLASS_CONFIG(_radioId) >> "connectors");
if (_connectors isEqualTo []) exitWith { _default };
private _type = (_connectors select 0) select 1;

private _names = [_default] + getArray (_config >> "componentVariants");
_names param [_names findIf { getNumber (_components >> _x >> "connector") == _type }, _default]
