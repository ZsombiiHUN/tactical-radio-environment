#include "script_component.hpp"

// Receive-end sound of analog channels (fnc_playReceiveEndSound); the plugin can only play sounds loaded first
LOAD_SOUND(TRE_SquelchTail);
LOAD_SOUND(TRE_RxStatic_Civil);
LOAD_SOUND(TRE_RxStatic_Vintage);
LOAD_SOUND(TRE_RxStatic_Modern);
LOAD_SOUND(TRE_RxStatic_Digital);
LOAD_SOUND(TRE_RxStatic_Secure);
LOAD_SOUND(TRE_RxTones_Civil);
LOAD_SOUND(TRE_RxTones_Vintage);
LOAD_SOUND(TRE_RxTones_Modern);
LOAD_SOUND(TRE_RxTones_Digital);
LOAD_SOUND(TRE_RxTones_Secure);

if (isServer) then {
    // Close the radio if it was opened in case of disconnection in order to prevent dead lock state
    GVAR(playerDisconnected) = addMissionEventHandler ["HandleDisconnect", {
        /*
         * Arguments:
         * 0: Disconnected unit <OBJECT>
         * 1: Unique DirectPlay ID <NUMBER>
         * 2: Steam ID of the leaving player <NUMBER>
         * 3: Profile name of the leaving player <STRING>
         */
        params ["_unit", "", "", ""];
        {
            if ([_x, "getState", "radioGuiOpened"] call EFUNC(sys_data,dataEvent)) then {
                [_x, "setState", ["radioGuiOpened", false]] call EFUNC(sys_data,dataEvent);

                [QEGVAR(sys_server,openRadioUpdate), [_x, false, _unit]] call CBA_fnc_localEvent;
            };
        } forEach (_unit getVariable [QEGVAR(sys_data,radioIdList), []]);

        // Rack and borrowed radios
        {
            if (HASH_GET(EGVAR(sys_server,radioOpenedBy),_x) isEqualTo _unit) then {
                [_x, "setState", ["radioGuiOpened", false]] call EFUNC(sys_data,dataEvent);
                [QEGVAR(sys_server,openRadioUpdate), [_x, false, _unit]] call CBA_fnc_localEvent;
            };
        } forEach HASH_KEYS(EGVAR(sys_server,radioOpenedBy));
    }];
};

if (!hasInterface) exitWith {};

// radio claiming handler
[QGVAR(returnRadioId), { _this call FUNC(onReturnRadioId) }] call CALLSTACK(CBA_fnc_addEventHandler);
[QGVAR(noRadioId), { _this call FUNC(onNoRadioId) }] call CALLSTACK(CBA_fnc_addEventHandler);

// main inventory thread
[] call FUNC(monitorRadios); // OK

// Set up radios with EDEN-defined object attribute
private _setup = parseSimpleArray (acre_player getVariable [QGVAR(setup), "[]"]);
if (_setup isNotEqualTo []) then {
    [{
        [] call EFUNC(api,isInitialized)
    }, {
        params ["_setup"];
        _setup call EFUNC(api,setupRadios);
        INFO("Applying EDEN-Defined Radio Setup attribute to carried radios");
    }, [_setup]] call CBA_fnc_waitUntilAndExecute;
};
