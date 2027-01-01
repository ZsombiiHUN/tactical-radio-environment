#include "script_component.hpp"
/*
 * Author: TRE Team
 * Tells the voice app everything it is told only once. Called whenever the connection to it opens: it may have started
 * after the game, or again, and messages from before that are lost.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_core_fnc_restorePluginState
 *
 * Public: No
 */

{
    ["setSetting", [_x, _y]] call EFUNC(sys_rpc,callRemoteProcedure);
} forEach GVAR(pluginSettings);

["setSoundSystemMasterOverride", [GVAR(inBriefing)]] call EFUNC(sys_rpc,callRemoteProcedure);

// Until then, fnc_coreInitPFH has yet to set it
if (ACRE_CORE_INIT) then {
    [EGVAR(api,selectableCurveScale)] call EFUNC(api,setSelectableVoiceCurve);
};
