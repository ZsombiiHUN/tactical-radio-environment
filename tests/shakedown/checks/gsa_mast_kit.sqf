// @check GSA-01 Mounting a mast uses it up, also the one of a complete antenna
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
{
    _x params ["_item", "_left"];
    private _gsa = ["vhf30108spike", AGLToASL [4010, 4000, 0], 0] call skd_fnc_create;
    private _result = ["p1", {
        params ["_gsa", "_item"];
        { player removeItem _x } forEach (player call T_parts);
        if (_item != "") then { player addItem _item };
        isNil { [player, _gsa, true] call tre_sys_gsa_fnc_handleMast };
        player call T_parts
    }, [_gsa, _item]] call skd_fnc_on;
    [_result, "==", _left, format ["left after mounting with '%1'", _item]] call skd_fnc_expect;
    ["p1", _antennas, "==", [["vhf30108Item"], ["vhf30108spike"]] select (_item == ""), "standing antenna", 3] call skd_fnc_expectOn;
    ["p1", { { deleteVehicle _x } forEach (nearestObjects [[4010, 4000, 0], ["vhf30108Item", "vhf30108spike"], 5]); true }] call skd_fnc_on;
} forEach [["ACRE_VHF30108MAST", []], ["ACRE_VHF30108", ["ACRE_VHF30108SPIKE"]], ["", []]];

["taking the mast off gives it back", {
    private _gsa = ["vhf30108Item", AGLToASL [4010, 4000, 0], 0] call skd_fnc_create;
    private _result = ["p1", {
        isNil { [player, _this select 0, false] call tre_sys_gsa_fnc_handleMast };
        player call T_parts
    }, [_gsa]] call skd_fnc_on;
    [_result, "==", ["ACRE_VHF30108MAST"], "in the inventory"] call skd_fnc_expect;
    ["p1", _antennas, "==", ["vhf30108spike"], "standing antenna", 3] call skd_fnc_expectOn;
}] call skd_fnc_step;
