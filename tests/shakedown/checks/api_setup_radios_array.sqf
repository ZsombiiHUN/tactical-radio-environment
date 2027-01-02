// @check API-01 tre_api_fnc_setupRadios leaves the array of the caller as it was
// @setups sp
// @tags api
// @timeout 40

private _channel = ["p1", {
    call skd_lib_radio;
    private _id = "ACRE_PRC152" call T_give;
    T_settings = [["ACRE_PRC152", 3], ["ACRE_PRC343", [2, 3]]];
    T_settings call tre_api_fnc_setupRadios;
    private _end = diag_tickTime + 1;
    waitUntil { diag_tickTime > _end };
    [_id] call tre_api_fnc_getRadioChannel
}, [], 25] call skd_fnc_on;
[_channel, "==", 3, "channel of the radio"] call skd_fnc_expect;
["p1", { T_settings }, "==", [["ACRE_PRC152", 3], ["ACRE_PRC343", [2, 3]]], "the array after the call"] call skd_fnc_expectOn;
