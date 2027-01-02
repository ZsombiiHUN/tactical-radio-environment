// @check GSA-03 A spike and a mast in the inventory become a complete antenna, and a connected radio is released
// @setups ace
// @tags gsa
// @timeout 90

private _unit = ["B_Soldier_F", AGLToASL [4006, 4000, 0], 0] call skd_fnc_create;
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
private _antennas = { nearestObjects [[4005, 4000, 0], ["vhf30108Item", "vhf30108spike"], 5] apply { typeOf _x } };
private _gsa = ["vhf30108spike", AGLToASL [4005, 4000, 0], 0] call skd_fnc_create;
private _id = ["p1", { call skd_lib_radio; "ACRE_PRC152" call T_give }, [], 20] call skd_fnc_on;
private _connected = { ([_this select 0, "getState", "externalAntennaConnected"] call tre_sys_data_fnc_dataEvent) param [0, false] };
["p1", { params ["_gsa", "_id"]; ["tre_sys_gsa_connectGsa", [_gsa, _id, player]] call CBA_fnc_serverEvent; true }, [_gsa, _id]] call skd_fnc_on;
["p1", _connected, "==", true, "radio connected", 5, [_id]] call skd_fnc_expectOn;

["mounting a mast keeps the radio connected", {
    ["p1", { player addItem "ACRE_VHF30108MAST"; isNil { [player, _this select 0, true] call tre_sys_gsa_fnc_handleMast }; true }, [_gsa]] call skd_fnc_on;
    ["p1", _antennas, "==", ["vhf30108Item"], "standing antenna", 3] call skd_fnc_expectOn;
    ["p1", _connected, "==", true, "radio connected", 3, [_id]] call skd_fnc_expectOn;
    ["p1", { ((nearestObjects [[4005, 4000, 0], ["vhf30108Item"], 5]) select 0) getVariable ["tre_sys_gsa_connectedRadio", ""] }, "==", _id, "radio on the new antenna", 3] call skd_fnc_expectOn;
}] call skd_fnc_step;
["taking it off and picking up the spike", {
    ["p1", { isNil { [player, (nearestObjects [[4005, 4000, 0], ["vhf30108Item"], 5]) select 0, false] call tre_sys_gsa_fnc_handleMast }; true }] call skd_fnc_on;
    ["p1", { player call T_parts }, "==", ["ACRE_VHF30108MAST"], "in the inventory", 3] call skd_fnc_expectOn;
    ["p1", { isNil { [player, (nearestObjects [[4005, 4000, 0], ["vhf30108spike"], 5]) select 0] call tre_sys_gsa_fnc_pickUp }; true }] call skd_fnc_on;
    ["p1", { player call T_parts }, "==", ["ACRE_VHF30108"], "in the inventory", 5] call skd_fnc_expectOn;
    ["p1", _connected, "==", false, "radio connected", 3, [_id]] call skd_fnc_expectOn;
    ["p1", _antennas, "==", [], "standing antennas", 3] call skd_fnc_expectOn;
}] call skd_fnc_step;
