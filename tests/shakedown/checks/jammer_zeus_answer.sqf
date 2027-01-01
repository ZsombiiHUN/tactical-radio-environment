// @check JAM-02 The Zeus module reports a jammer once the server has it, and says so when it was refused
// @setups server-one
// @tags jamming zeus
// @timeout 90

private _box = ["Land_WoodenBox_F", AGLToASL [4040, 4000, 0], 0] call skd_fnc_create;
["server", {
    private _logic = createGroup sideLogic createUnit ["ModuleCurator_F", [4000, 4000, 0], [], 0, "NONE"];
    (_this select 0) assignCurator _logic;
    T_curator = _logic;
    true
}, [["p1"] call skd_fnc_player]] call skd_fnc_on;
["p1", { !isNull getAssignedCuratorLogic player }, "==", true, "is Zeus", 10] call skd_fnc_expectOn;
["p1", {
    T_box = _this select 0;
    T_shown = { params ["_text"]; (allControls findDisplay 312) findIf { toUpper ctrlText _x == toUpper localize _text } >= 0 };
    T_place = {
        missionNamespace setVariable ["bis_fnc_curatorObjectPlaced_mouseOver", ["OBJECT", T_box]];
        isNil { [(createGroup sideLogic) createUnit ["Logic", [4000, 4000, 0], [], 0, "NONE"]] call tre_sys_jamming_fnc_zeusModuleJammer };
        true
    };
    T_onBox = { private _count = 0; { if ((_y select 0) isEqualTo T_box) then { _count = _count + 1 } } forEach tre_sys_jamming_globalJammers; _count };
    true
}, [_box]] call skd_fnc_on;
// Not at once: Arma refuses while the new Zeus is still being set up
["p1", { if (isNull findDisplay 312) then { openCuratorInterface }; !isNull findDisplay 312 }, "==", true, "Zeus is open", 20] call skd_fnc_expectOn;

private _steps = [
    ["refused by the server setting", 2, "STR_tre_sys_jamming_zeus_notAdded", 0],
    ["allowed", 0, "STR_tre_sys_jamming_zeus_added", 1],
    ["placed again: removed", 0, "STR_tre_sys_jamming_zeus_removed", 0]
];
{
    _x params ["_name", "_setting", "_text", "_count"];
    ["server", { tre_sys_jamming_clientJammers = _this select 0; true }, [_setting]] call skd_fnc_on;
    // Arma drops a message that comes less than 0.1 s after the last one
    ["p1", { private _end = diag_tickTime + 0.5; waitUntil { diag_tickTime > _end }; call T_place }] call skd_fnc_on;
    ["p1", { call T_onBox }, "==", _count, _name + ": jammers on the object", 5] call skd_fnc_expectOn;
    ["p1", { _this call T_shown }, "==", true, _name + ": message", 5, [_text]] call skd_fnc_expectOn;
} forEach _steps;

["placed twice before the server answers", {
    ["p1", { isNil { call T_place; call T_place }; true }] call skd_fnc_on;
    ["p1", { private _end = diag_tickTime + 2; waitUntil { diag_tickTime > _end }; call T_onBox }, "==", 1, "jammers on the object"] call skd_fnc_expectOn;
}] call skd_fnc_step;
["p1", { findDisplay 312 closeDisplay 2; true }] call skd_fnc_on;
["server", { deleteGroup group T_curator; deleteVehicle T_curator; true }] call skd_fnc_on;
