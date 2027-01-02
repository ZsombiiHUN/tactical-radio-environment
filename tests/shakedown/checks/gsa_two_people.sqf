// @check GSA-02 Two people who take the same antenna or mast get one between them
// @setups ace
// @tags gsa
// @timeout 60

private _unit = ["B_Soldier_F", AGLToASL [4011, 4000, 0], 0] call skd_fnc_create;
["p1", {
    params ["_unit"];
    {
        private _u = _x;
        removeBackpack _u;
        _u addBackpack "B_Carryall_khk";
        { _u removeItem _x } forEach (items _u select { "VHF30108" in _x });
    } forEach [player, _unit];
    T_parts = { (items _this) select { "VHF30108" in _x } };
    true
}, [_unit]] call skd_fnc_on;
private _antennas = { nearestObjects [[4010, 4000, 0], ["vhf30108Item", "vhf30108spike"], 5] apply { typeOf _x } };
private _parts = { ((player call T_parts) + ((_this select 0) call T_parts)) };
private _clear = { { private _u = _x; { _u removeItem _x } forEach (_u call T_parts) } forEach [player, _this select 0]; true };

["picking up", {
    private _gsa = ["vhf30108spike", AGLToASL [4010, 4000, 0], 0] call skd_fnc_create;
    private _result = ["p1", {
        params ["_gsa", "_unit"];
        isNil { [player, _gsa] call tre_sys_gsa_fnc_pickUp };
        sleep 0.4;
        isNil { [_unit, _gsa] call tre_sys_gsa_fnc_pickUp };
        sleep 2;
        (player call T_parts) + (_unit call T_parts)
    }, [_gsa, _unit]] call skd_fnc_on;
    [_result, "==", ["ACRE_VHF30108SPIKE"], "antennas received"] call skd_fnc_expect;
    ["p1", _antennas, "==", [], "standing antennas"] call skd_fnc_expectOn;
    ["p1", _clear, [_unit]] call skd_fnc_on;
}] call skd_fnc_step;
["taking the mast off", {
    private _gsa = ["vhf30108Item", AGLToASL [4010, 4000, 0], 0] call skd_fnc_create;
    ["p1", { params ["_gsa", "_unit"]; isNil { { [_x, _gsa, false] call tre_sys_gsa_fnc_handleMast } forEach [player, _unit] }; true }, [_gsa, _unit]] call skd_fnc_on;
    ["p1", _parts, "==", ["ACRE_VHF30108MAST"], "masts received", 3, [_unit]] call skd_fnc_expectOn;
    ["p1", _antennas, "==", ["vhf30108spike"], "standing antennas", 3] call skd_fnc_expectOn;
    ["p1", _clear, [_unit]] call skd_fnc_on;
    ["p1", { { deleteVehicle _x } forEach (nearestObjects [[4010, 4000, 0], ["vhf30108Item", "vhf30108spike"], 5]); true }] call skd_fnc_on;
}] call skd_fnc_step;
["mounting a mast", {
    private _gsa = ["vhf30108spike", AGLToASL [4010, 4000, 0], 0] call skd_fnc_create;
    ["p1", { params ["_gsa", "_unit"]; isNil { { _x addItem "ACRE_VHF30108MAST"; [_x, _gsa, true] call tre_sys_gsa_fnc_handleMast } forEach [player, _unit] }; true }, [_gsa, _unit]] call skd_fnc_on;
    ["p1", _parts, "==", ["ACRE_VHF30108MAST"], "the second mast is given back", 3, [_unit]] call skd_fnc_expectOn;
    ["p1", _antennas, "==", ["vhf30108Item"], "standing antennas", 3] call skd_fnc_expectOn;
}] call skd_fnc_step;
