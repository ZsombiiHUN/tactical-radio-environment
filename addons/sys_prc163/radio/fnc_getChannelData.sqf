#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * Data event getChannelData: the data of a preset, in the format of getCurrentChannelData.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event <STRING>
 * 2: Event data <ANY>
 * 3: Radio data <HASH>
 *
 * Return Value:
 * Channel data <HASH>
 *
 * Example:
 * ["ACRE_PRC163_ID_1", "getChannelData", 4] call tre_sys_data_fnc_dataEvent
 *
 * Public: No
 */

params ["", "", "_eventData", "_radioData"];

private _channels = HASH_GET(_radioData,"channels");
private _channel = HASHLIST_SELECT(_channels,(0 max _eventData) min (count _channels - 1));

private _return = HASH_CREATE;
// Only plain single channel presets so far (no SATCOM, TSM or ANW2 waveforms)
HASH_SET(_return,"mode","singleChannel");
{
    HASH_SET(_return,_x,HASH_GET(_channel,_x));
} forEach ["frequencyTX", "frequencyRX", "CTCSSTx", "CTCSSRx", "modulation", "encryption", "TEK", "trafficRate",
    "syncLength", "squelch", "rxOnly", "channelMode", "description"];
HASH_SET(_return,"power",HASH_GET(_channel,"power"));
_return
