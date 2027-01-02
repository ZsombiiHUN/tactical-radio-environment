// @check ZEUS-01 The voice chosen for a remote-controlled unit is remembered for that unit
// @setups sp
// @tags zeus

private _unit = ["B_Soldier_F", AGLToASL [4010, 4000, 0], 0] call skd_fnc_create;
private _result = ["p1", {
    params ["_unit"];
    private _result = [];
    private _old = [acre_current_player, acre_player];
    isNil {
        acre_current_player = _unit;
        {
            [_x] call tre_sys_zeus_fnc_setUsePlayer;
            _result pushBack [_unit getVariable "tre_sys_zeus_usePlayer", acre_player isEqualTo player];
        } forEach [false, true, false];
        acre_current_player = _old select 0;
        acre_player = _old select 1;
    };
    _result
}, [_unit]] call skd_fnc_on;
[_result, "==", [[false, false], [true, true], [false, false]], "remembered, speaks as the player"] call skd_fnc_expect;
