#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Used to handle a keypress of multiPttKeyPress.
 *
 * Arguments:
 * 0: Radio PTT index: 0-2 alternative PTT keys, -1 default PTT, -3 - n receiver n of the active multi-channel radio
 *    (PTT_KEY_RECEIVER) <Number>
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * [1] call tre_sys_core_fnc_handleMultiPttKeyPress
 *
 * Public: No
 */

TRACE_1("got ptt press",_this);

if (ACRE_IS_SPECTATOR) exitWith { true };
if (IS_MUTED(acre_player)) exitWith {
    if (alive acre_player) then {[localize LSTRING(mutedUnconscious)] call FUNC(radioHint)};
    true
}; // Unconscious: cannot key a radio

// Receiver keys transmit on one receiver of the active radio, when it has that many (multi-channel radios)
private _receiverIndex = PTT_KEY_RECEIVER - (_this select 0);
private _receiverKey = _receiverIndex >= 0;
if (_receiverKey && {ACRE_ACTIVE_RADIO == "" || {_receiverIndex >= ([ACRE_ACTIVE_RADIO] call EFUNC(sys_radio,receiverCount))}}) exitWith {false};

if ( GVAR(pttKeyDown) && {!isNil QGVAR(delayReleasePTT_Handle)} ) then {
    [[GVAR(pttRadioId), true]] call DFUNC(doHandleMultiPttKeyPressUp);
} else {
    if (GVAR(pttKeyDown)) exitWith { true };
};

if (ACRE_ACTIVE_PTTKEY == -2) then {

    ACRE_ACTIVE_PTTKEY = _this select 0;
    private _sendRadio = "";
    if (_receiverKey || {ACRE_ACTIVE_PTTKEY == -1}) then {
        _sendRadio = ACRE_ACTIVE_RADIO;
    } else {
        private _radioList = [] call EFUNC(sys_data,getPlayerRadioList);
        if (ACRE_ACTIVE_PTTKEY <= (count _radioList) - 1) then {
            if ((count ACRE_ASSIGNED_PTT_RADIOS) > 0) then {
                if (acre_player isEqualTo player) then { // using zeus player voice
                    private _sortList = [ACRE_ASSIGNED_PTT_RADIOS, _radioList] call EFUNC(sys_data,sortRadioList);
                    // This will handle cleanup automatically too
                    ACRE_ASSIGNED_PTT_RADIOS = _sortList select 0;
                    _radioList = _sortList select 1;
                } else {
                    private _sortList = [ACRE_ASSIGNED_PTT_RADIOS_REMOTE, _radioList] call EFUNC(sys_data,sortRadioList);
                    // This will handle cleanup automatically too
                    ACRE_ASSIGNED_PTT_RADIOS_REMOTE = _sortList select 0;
                    _radioList = _sortList select 1;
                };
            };
            _sendRadio = _radioList select ACRE_ACTIVE_PTTKEY;
            [_sendRadio] call EFUNC(sys_radio,setActiveRadio);
        };
    };

    if (_sendRadio != "") then {
        private _on = [_sendRadio, "getOnOffState"] call EFUNC(sys_data,dataEvent);
        if (_on == 0) then {[localize LSTRING(radioOff)] call FUNC(radioHint)};
        if (_on == 1) then {
            // Multi-channel radios get the receiver to transmit on, [] for their focused one
            private _initiateRadio = [_sendRadio, "handlePTTDown", [[], [_receiverIndex]] select _receiverKey] call EFUNC(sys_data,transEvent);

            if (_initiateRadio) then {
                ACRE_BROADCASTING_RADIOID = _sendRadio;
                // diag_log text format["ASSIGNED ACRE_BROADCASTING_RADIOID KEYDOWN: %1", ACRE_BROADCASTING_RADIOID];
                GVAR(pttKeyDown) = true;
                GVAR(pttRadioId) = _sendRadio;

                private _ear = [_sendRadio, "getSpatial"] call EFUNC(sys_data,dataEvent);
                GVAR(monitorEar) = if (isNil "_ear") then {0} else {_ear};
                ["startRadioSpeaking", [[_sendRadio] call FUNC(encodeRadioId), GVAR(monitorEar)]] call EFUNC(sys_rpc,callRemoteProcedure);
                [] call FUNC(showBroadCastHint);
            };
        };
    };
};

true
