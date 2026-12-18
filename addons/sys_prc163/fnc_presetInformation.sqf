#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Registers the AN/PRC-163 presets: default (all sides), default2 (east), default3 (west) and default4
 * (independent), 99 net presets each. The frequencies are the AN/PRC-152's and AN/PRC-148's (same preset number,
 * same net), so the radios work together out of the box.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_prc163_fnc_presetInformation
 *
 * Public: No
 */

{
    _x params ["_preset", "_offset"];
    private _presetData = HASH_CREATE;
    private _channels = HASHLIST_CREATELIST(["frequencyTX"]);
    private _usedFrequencies = [];
    for "_i" from 0 to PRESET_COUNT - 1 do {
        // Frequency plan of the AN/PRC-148 and AN/PRC-152 (6.25 kHz steps, 125 kHz apart)
        private _frequency = (950 + _offset + _i * 2) * 0.0625;
        if (_usedFrequencies findIf {abs (_x - _frequency) <= 0.25} == -1) then {
            _usedFrequencies pushBack _frequency;
        };

        private _channel = HASHLIST_CREATEHASH(_channels);
        HASH_SET(_channel,"frequencyTX",_frequency);
        HASH_SET(_channel,"frequencyRX",_frequency);
        HASH_SET(_channel,"power",POWER_LOS);
        HASH_SET(_channel,"encryption",0);
        HASH_SET(_channel,"channelMode","BASIC");
        private _description = format ["FMLOSVOC%1", [_i + 1, 2] call CBA_fnc_formatNumber];
        HASH_SET(_channel,"description",_description);
        HASH_SET(_channel,"CTCSSTx",250.3);
        HASH_SET(_channel,"CTCSSRx",250.3);
        HASH_SET(_channel,"modulation","FM");
        HASH_SET(_channel,"TEK",1);
        HASH_SET(_channel,"trafficRate",16);
        HASH_SET(_channel,"syncLength",256);
        HASH_SET(_channel,"squelch",3);
        HASH_SET(_channel,"rxOnly",false);
        HASHLIST_PUSH(_channels,_channel);
    };
    HASH_SET(_presetData,"channels",_channels);
    ["ACRE_PRC163", _preset, _presetData] call EFUNC(sys_data,registerRadioPreset);
} forEach [["default", 0], ["default2", 200], ["default3", 400], ["default4", 600]];
