// Run from a scheduled client script in a disposable ACE + UM test mission with an active radio.
// The player must start awake, with spectator mode off. Results go to the client RPT.
private _mode = UM_unconVoice_mode;
private _arrestMute = UM_unconVoice_arrestMute;
UM_unconVoice_arrestMute = true;
private _check = {
    params ["_name", "_expected"];
    private _actual = [tre_sys_core_pttKeyDown, ACRE_ACTIVE_PTTKEY, [player] call tre_sys_core_fnc_isMuted];
    diag_log text format ["TREUM %1 %2: got %3 expected %4", ["FAIL", "PASS"] select (_actual isEqualTo _expected), _name, _actual, _expected];
};

UM_unconVoice_mode = 1;
[-1] call tre_sys_core_fnc_handleMultiPttKeyPress;
sleep 0.5;
["held before knockout", [true, -1, false]] call _check;
[player, true, 600, true] call ace_medical_fnc_setUnconscious;
sleep 3;
["Talk only releases radio", [false, -2, false]] call _check;

UM_unconVoice_mode = 2;
sleep 2;
[-1] call tre_sys_core_fnc_handleMultiPttKeyPress;
sleep 1;
["held while down", [true, -1, false]] call _check;
player setVariable ["ace_medical_inCardiacArrest", true, true];
sleep 3;
["arrest releases radio and mutes", [false, -2, true]] call _check;

[] call tre_sys_core_fnc_handleMultiPttKeyPressUp;
player setVariable ["ace_medical_inCardiacArrest", false, true];
[player] call ace_medical_treatment_fnc_fullHealLocal;
[player, false, 0, true] call ace_medical_fnc_setUnconscious;
sleep 3;
["awake without automatic re-key", [false, -2, false]] call _check;
UM_unconVoice_mode = _mode;
UM_unconVoice_arrestMute = _arrestMute;
