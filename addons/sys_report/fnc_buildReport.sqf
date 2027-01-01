#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Builds the radio report: versions, settings, the player's radios and the last transmissions with the reason each
 * was heard or not. Holds no player names, player IDs, encryption keys or server details. The lines starting with # are
 * read by tools/compare_reports.py: keep both in step and raise REPORT_FORMAT when they change.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * Lines of the report <ARRAY>
 *
 * Example:
 * [] call tre_sys_report_fnc_buildReport
 *
 * Public: No
 */

private _setting = {
    params ["_name", ["_default", "?"]];
    missionNamespace getVariable [_name, _default]
};
private _checks = [];

// Voice plugin
private _connected = [] call EFUNC(api,isVOIPConnected);
private _plugin = [QEGVAR(sys_core,pluginVersion), "unknown"] call _setting;
if (!_connected) then {
    _checks pushBack "The voice plugin (TeamSpeak) is not connected to the game.";
};
if (_connected && {_plugin != QUOTE(VERSION_PLUGIN)}) then {
    _checks pushBack format ["The voice plugin has version %1, the mod %2. They must be the same.", _plugin, QUOTE(VERSION_STR)];
};

// Terrain
private _mapResult = [QEGVAR(sys_core,mapLoadResult), -100] call _setting;
private _map = switch (true) do {
    case (_mapResult == -100): { "not loaded yet" };
    case (_mapResult >= 0): { "loaded" };
    default { "NOT AVAILABLE" };
};
if (_mapResult < 0) then {
    _checks pushBack format ["Terrain data is %1: hills do not weaken signals.", toLower _map];
};
private _terrain = [QEGVAR(sys_signal,terrainScaling), 1] call _setting;
if (_terrain == 0) then {
    _checks pushBack "The terrain loss setting is 0: hills do not weaken signals.";
};
if ([QEGVAR(sys_core,lowered), false] call _setting) then {
    _checks pushBack "The headset is lowered: radios are very quiet.";
};

// Radios
private _radios = [] call EFUNC(sys_data,getPlayerRadioList);
// A radio without data (its ID was handed out, but it was never set up) answers nothing and is missing in that list
{
    if (_x call EFUNC(sys_radio,isUniqueRadio) && {isNil {[_x, "getOnOffState"] call EFUNC(sys_data,dataEvent)}}) then {
        _radios pushBackUnique _x;
    };
} forEach ([acre_player] call EFUNC(sys_core,getGear));
_radios = _radios apply {
    private _id = _x;
    private _state = [_id, "getOnOffState"] call EFUNC(sys_data,dataEvent);
    if (isNil "_state") then {
        _checks pushBack format ["%1 was never set up and cannot work. This looks like a TRE bug. Drop it and take a new one.", _id];
        format ["%1 | NOT SET UP", _id]
    } else {
        private _on = _state == 1;
        private _volume = [_id, "getVolume"] call EFUNC(sys_data,dataEvent);
        private _tx = [[_id, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent), true] call FUNC(readChannel);
        private _rx = (([_id] call EFUNC(sys_radio,getReceiveChannelData)) apply { [_x, false] call FUNC(readChannel) }) - [[]];
        if (!_on) then { _checks pushBack format ["%1 is switched off.", _id]; };
        if (_volume <= 0) then { _checks pushBack format ["%1 has its volume at zero.", _id]; };
        private _frequency = _tx param [CHANNEL_FREQUENCY, -1];
        if (_frequency > 0 && {_rx isNotEqualTo []} && {_rx findIf { (_x select CHANNEL_FREQUENCY) == _frequency } < 0}) then {
            _checks pushBack format ["%1 sends and listens on different frequencies. Fine for a repeater, otherwise a typing mistake.", _id];
        };
        format ["%1 | %2 | volume %3%4 | channel %5 | %6 | %7", _id, ["OFF", "on"] select _on, round (_volume * 100), "%",
            [_id] call EFUNC(api,getRadioChannel), [_tx, true] call FUNC(channelText),
            (_rx apply { [_x, false] call FUNC(channelText) }) joinString " + "]
    }
};
if (_radios isEqualTo []) then {
    _checks pushBack "You carry no radio.";
    _radios = ["none"];
};

// Transmissions, newest first, the running ones too
private _entries = +GVAR(entries);
{
    private _entry = +(_y select 1);
    _entry set [ENTRY_DURATION, diag_tickTime - (_entry select ENTRY_START)];
    _entries pushBack _entry;
} forEach GVAR(active);
reverse _entries;
private _problems = createHashMap;
private _lines = _entries apply {
    _x params ["_kind", "_time", "_duration", "_txId", "_tx", "_distance", "_rxId", "_rx", "_codes", "_dbm", "", "_clock"];
    private _line = format ["#%1 | T%2 | %3 UTC | %4s | %5 | %6", _kind, _time toFixed 1, _clock, _duration toFixed 1, _txId, [_tx, true] call FUNC(channelText)];
    if (_kind == "SENT") then {
        _line
    } else {
        private _total = 0;
        private _code = "none";
        private _most = 0;
        {
            _total = _total + _y;
            if (_y > _most) then { _most = _y; _code = _x; };
        } forEach _codes;
        private _heard = _codes getOrDefault ["heard", 0];
        if (_heard == 0 && {!(_code in ["none", "calculating"])}) then {
            _problems set [_code, (_problems getOrDefault [_code, 0]) + 1];
        };
        private _signal = if (_dbm isEqualTo []) then { "-" } else { format ["%1..%2dBm", (_dbm select 0) toFixed 0, (_dbm select 1) toFixed 0] };
        private _rxText = [_rx, false] call FUNC(channelText);
        // Whether the keys match is all that is needed, not the key itself
        if (_tx param [CHANNEL_ENCRYPTED, false] && {_rx param [CHANNEL_ENCRYPTED, false]}) then {
            _rxText = _rxText + ([" (different key)", " (same key)"] select ((_tx select [CHANNEL_KEY, 2]) isEqualTo (_rx select [CHANNEL_KEY, 2])));
        };
        format ["%1 | about %2m | %3 | %4 | %5 | heard %6/%7 | %8 | %9", _line, _distance, _rxId, _rxText, _signal, _heard, _total, _code, [_code] call FUNC(explain)]
    }
};
{
    _checks pushBack format ["%1 transmission(s) not heard: %2", _y, [_x] call FUNC(explain)];
} forEach _problems;
if (_checks isEqualTo []) then { _checks = ["Nothing wrong found on this side."]; };
if (_lines isEqualTo []) then { _lines = ["none"]; };

private _vehicle = objectParent acre_player;
private _product = productVersion;
private _utc = systemTimeUTC;
["TRE RADIO REPORT, format " + str REPORT_FORMAT,
    format ["TRE %1 | plugin %2 | Arma %3.%4 | %5", QUOTE(VERSION_STR), _plugin, (_product select 2) / 100, _product select 3, ["singleplayer", "multiplayer"] select isMultiplayer],
    format ["%1-%2-%3 %4:%5 UTC | T%6 | map %7 | terrain data %8", _utc select 0, [_utc select 1, 2] call CBA_fnc_formatNumber, [_utc select 2, 2] call CBA_fnc_formatNumber,
        [_utc select 3, 2] call CBA_fnc_formatNumber, [_utc select 4, 2] call CBA_fnc_formatNumber, ([time, serverTime] select isMultiplayer) toFixed 1, worldName, _map],
    format ["You: grid %1 | %2m above sea level | %3 | %4", mapGridPosition acre_player, round ((getPosASL acre_player) select 2), toLower stance acre_player,
        if (isNull _vehicle) then { "on foot" } else { "in " + typeOf _vehicle }],
    format ["Settings: terrain loss %1 | ignore antenna direction %2 | interference %3 | full duplex %4 | enhanced audio %5 | radio noise %6 (level %7) | radio volume %8",
        _terrain, ([QEGVAR(sys_signal,omnidirectionalRadios), 0] call _setting) isEqualTo 1, [QEGVAR(sys_core,interference)] call _setting, [QEGVAR(sys_core,fullDuplex)] call _setting,
        [QEGVAR(sys_core,enhancedAudio)] call _setting, [QEGVAR(sys_core,radioNoise)] call _setting, [QEGVAR(sys_core,radioNoiseLevel)] call _setting, [QEGVAR(sys_core,globalVolume)] call _setting],
    "", "WHAT TRE FOUND"]
+ (_checks apply { "- " + _x })
+ ["", "YOUR RADIOS"] + _radios
+ ["", "LAST TRANSMISSIONS (your side only, newest first)"] + _lines
+ ["END OF TRE RADIO REPORT"]
