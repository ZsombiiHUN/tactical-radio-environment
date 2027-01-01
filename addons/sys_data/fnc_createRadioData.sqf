#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Creates the record of a radio or rack whose ID was handed out. It is empty until the radio is set up, see
 * fnc_isRadioInitialized, or a copy of another radio's.
 *
 * Arguments:
 * 0: Unique radio ID <STRING>
 * 1: ID of the radio to copy, "" for none <STRING> (default: "")
 *
 * Return Value:
 * None
 *
 * Example:
 * ["acre_prc152_id_1"] call tre_sys_data_fnc_createRadioData
 *
 * Public: No
 */

params ["_radioId", ["_sourceId", ""]];

private _source = nil;
if (_sourceId != "") then { _source = HASH_GET(GVAR(radioData),_sourceId); };

// The source can be missing, for example an ID from a saved loadout that was never handed out
private _radioData = if (isNil "_source") then { HASH_CREATE } else { HASH_COPY(_source) };
HASH_SET(GVAR(radioData),_radioId,_radioData);
