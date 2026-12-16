// Inspect TMF output without assigning radios or selecting channels here.
private _deadline = diag_tickTime + 90;
waitUntil {sleep 0.5; !isNil "tmf_acre2_networksCreated" || {diag_tickTime > _deadline}};
if (isNil "tmf_acre2_networksCreated") exitWith {diag_log "TRE_TMF FAIL preset timeout"};
private _freqs = [];
private _valid = true;
{
    private _field = ["ACRE_PRC152", "tmf_preset0", _forEachIndex + 1];
    private _tx = (_field + ["frequencyTX"]) call acre_api_fnc_getPresetChannelField;
    private _rx = (_field + ["frequencyRX"]) call acre_api_fnc_getPresetChannelField;
    private _label = (_field + ["label"]) call acre_api_fnc_getPresetChannelField;
    if (isNil "_tx" || {isNil "_rx"} || {isNil "_label"} || {_tx != _rx} || {_tx <= 0} || {_label != _x}) then {
        _valid = false;
    } else {
        _freqs pushBackUnique _tx;
    };
} forEach ["ALPHA", "BRAVO"];
diag_log format ["TRE_TMF presets %1 %2", ["FAIL", "PASS"] select (_valid && {count _freqs == 2}), _freqs];
if (!hasInterface) exitWith {};

private _expected = ((group player getVariable ["TMF_Channellist", [-2]]) select 0) + 1;
private _channel = -1;
waitUntil {
    sleep 1;
    private _radio = ["ACRE_PRC152"] call acre_api_fnc_getRadioByType;
    if (!isNil "_radio") then {_channel = [_radio] call acre_api_fnc_getRadioChannel};
    (_channel == _expected && {time > 10}) || {diag_tickTime > _deadline}
};
diag_log format ["TRE_TMF allocation %1 JIP=%2 expected=%3 actual=%4",
    ["FAIL", "PASS"] select (_channel == _expected), didJIP, _expected, _channel];
