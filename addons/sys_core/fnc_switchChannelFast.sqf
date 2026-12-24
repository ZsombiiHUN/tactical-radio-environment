#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Handles the channel switching keybind.
 *
 * Arguments:
 * 0: Channel change amount (expected -1 or 1) <NUMBER>
 *
 * Return Value:
 * Handled <BOOL>
 *
 * Example:
 * [1] call tre_sys_core_fnc_switchChannelFast
 *
 * Public: No
 */

params ["_dir"];

private _return = false;
private _radioId = ACRE_ACTIVE_RADIO;

private _radioType = [_radioId] call EFUNC(sys_radio,getRadioBaseClassname);
private _typeName = getText (configFile >> "CfgAcreComponents" >> _radioType >> "name");
private _isManpack = getNumber (configFile >> "CfgAcreComponents" >> _radioType >> "isPackRadio");
private _isRackRadio = (!isNull objectParent acre_player) && {_radioId in (([vehicle acre_player] call EFUNC(api,getVehicleRacks)) apply {[_x] call EFUNC(api,getMountedRackRadio)})} && {[_radioId, acre_player] call EFUNC(sys_rack,isRadioAccessible)};

if (_isManpack == 0 || {_isRackRadio}) then {
    private _channel = [_radioId] call EFUNC(api,getRadioChannel);

    // How the radio steps (CfgWeapons): within blocks of tre_fastChannelBlock channels, around tre_fastChannelWrap
    // channels, or one up and down
    private _config = configFile >> "CfgWeapons" >> _radioType;
    private _block = getNumber (_config >> "tre_fastChannelBlock");
    private _wrap = getNumber (_config >> "tre_fastChannelWrap");
    switch (true) do {
        case (_radioType == "ACRE_PRC77"): {
            _channel = (_channel select 0) + _dir;
            if (_channel > 22) then {
                _channel = 0;
            };
            if (_channel < 0) then {
                _channel = 22;
            };
        };
        case (_block > 0): {
            private _currentBlock = floor((_channel-1) / _block);
            _channel = ((_channel + _dir) max (_currentBlock*_block + 1)) min ((_currentBlock + 1)*_block);
        };
        case (_wrap > 0): {
            _channel = (_channel + _dir + _wrap - 1) % _wrap + 1;
        };
        default {
            _channel = _channel + _dir;
        };
    };

    _return = [_radioId,_channel] call EFUNC(api,setRadioChannel);
    [_radioId] call EFUNC(sys_radio,rememberChannel);

    private _listInfo = [_radioId, "getListInfo"] call EFUNC(sys_data,dataEvent);
    ["acre_switchChannel", _typeName, _listInfo, "", 0.5, EGVAR(sys_list,SwitchChannelColor)] call EFUNC(sys_list,displayHint);
    ["Acre_GenericClick", [0,0,0], [0,0,0], 1, false] call EFUNC(sys_sounds,playSound);
};

_return
