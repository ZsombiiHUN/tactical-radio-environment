#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Returns whether the radio can be used to transmit or is only used passively (receive only).
 *
 * Arguments:
 * 0: Unique radio ID <STRING>
 *
 * Return Value:
 * Can transmit throught the radio <BOOL>
 *
 * Example:
 * ["acre_prc152_id_1"] call tre_sys_radio_fnc_canUnitTransmit
 *
 * Public: No
 */

params ["_radioId"];

private _canTransmit = true;
private _vehicle = vehicle acre_player;

// Underwater or restrained (ACE handcuffed/surrendering)
private _blockedReason = [acre_player] call EFUNC(sys_core,radioBlockedReason);
if (_blockedReason != "") exitWith {
    [localize ([LSTRING(noTransmitRestrained), LSTRING(noTransmitUnderwater)] select (_blockedReason == "underwater"))] call EFUNC(sys_core,radioHint);
    false
};

// The acre_* names are what ACE (unconscious, captive) and ACRE2 missions set: TRE's rename must not drop them.
if (acre_player getVariable [QEGVAR(sys_core,isDisabled), false] || {acre_player getVariable ["acre_sys_core_isDisabled", false]}) exitWith {
    [localize ELSTRING(sys_core,mutedRadio)] call EFUNC(sys_core,radioHint);
    false
};
if (acre_player getVariable [QEGVAR(sys_core,isDisabledRadio), false] || {acre_player getVariable ["acre_sys_core_isDisabledRadio", false]}) exitWith {
    [localize ELSTRING(sys_core,mutedRadio)] call EFUNC(sys_core,radioHint);
    false
};

if (_vehicle != acre_player) then {
    if ((_radioId in ACRE_ACCESSIBLE_RACK_RADIOS || {_radioId in ACRE_HEARABLE_RACK_RADIOS}) && {[_radioId, acre_player] call EFUNC(sys_rack,isRadioHearable)}) then {
        // Check if radio is in intercom.
        if ([_radioId, acre_player, _vehicle] call EFUNC(sys_rack,isRadioHearable)) then {
            private _functionality = [_radioId, _vehicle, acre_player] call EFUNC(sys_intercom,getRackRxTxCapabilities);
            if (_functionality == RACK_NO_MONITOR || _functionality == RACK_RX_ONLY) then {
                [localize LSTRING(noTransmitIntercom)] call EFUNC(sys_core,radioHint);
                _canTransmit = false;
            };
        };
    };
};

if (_canTransmit && {_radioId in ACRE_EXTERNALLY_USED_PERSONAL_RADIOS}) exitWith {
    [localize LSTRING(noTransmitExternal)] call EFUNC(sys_core,radioHint);
    false
};

if (_canTransmit && {_radioId in ACRE_BLOCKED_TRANSMITTING_RADIOS}) exitWith {
    [localize LSTRING(alreadyTransmitting)] call EFUNC(sys_core,radioHint);
    false
};

_canTransmit
