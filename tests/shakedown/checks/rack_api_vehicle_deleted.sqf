// @check RACK-06 The rack API stops waiting for a vehicle that is deleted in the same frame
// @setups sp
// @tags racks
// @timeout 60

// Everything CBA still waits for that has this vehicle, which is null once it is deleted, in its arguments
private _waiting = { { (_x select 2) isEqualType [] && {(_x select 2) findIf { _x isEqualType objNull && {isNull _x} } != -1} } count cba_common_waitUntilAndExecArray };
private _before = ["p1", _waiting] call skd_fnc_on;
{
    _x params ["_name", "_call"];
    private _vehicle = ["B_MRAP_01_F", AGLToASL [4030, 4000, 0], 0] call skd_fnc_create;
    isNil { _vehicle call _call; deleteVehicle _vehicle };
    private _frame = diag_frameNo + 20;
    waitUntil { diag_frameNo > _frame };
    ["p1", _waiting, "==", _before, format ["still waiting after %1", _name]] call skd_fnc_expectOn;
} forEach [
    ["addRackToVehicle", { [_this, ["ACRE_VRC110", "Test", "T", true, ["inside"], [], "", [], []], true] call tre_api_fnc_addRackToVehicle }],
    ["initVehicleRacks", { [_this] call tre_api_fnc_initVehicleRacks }],
    ["removeAllRacksFromVehicle", { [_this] call tre_api_fnc_removeAllRacksFromVehicle }]
];
