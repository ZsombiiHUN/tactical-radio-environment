#include "..\script_component.hpp"
/*
 * Author: TRE contributors
 * List fields in display order with optional values and their LCD labels.
 *
 * Arguments:
 * 0: Menu <STRING>
 *
 * Return Value:
 * Menu rows <ARRAY>
 *
 * Example:
 * ["pgm"] call tre_sys_prc163_fnc_menuItems
 *
 * Public: No
 */

params ["_menu"];

private _switch = [localize LSTRING(off), localize LSTRING(on)];
private _power = ["power", localize LSTRING(power), [250, 1000, 2000, 5000], [
    localize LSTRING(quarter), localize LSTRING(watt), localize LSTRING(twoWatts), localize LSTRING(fiveWatts)
]];
switch (_menu) do {
    case "opt": {[
        ["audio", localize LSTRING(audio)],
        _power,
        ["display", localize LSTRING(display)],
        ["lock", localize LSTRING(lock), [false, true], _switch],
        ["bands", localize LSTRING(bands)],
        ["info", localize LSTRING(info)]
    ]};
    case "audio": {[
        ["ear", localize LSTRING(ear), [0, -1, 1], [localize LSTRING(both), localize LSTRING(left), localize LSTRING(right)]],
        ["speaker", localize LSTRING(speaker), [false, true], _switch]
    ]};
    case "display": {[
        ["light", localize LSTRING(light), [0, 1, 2], [localize LSTRING(off), localize LSTRING(low), localize LSTRING(high)]],
        ["clock", localize LSTRING(clock), [false, true], [localize LSTRING(local), localize LSTRING(utc)]]
    ]};
    case "pgm": {[
        ["description", localize LSTRING(name)],
        ["frequencyRX", localize LSTRING(rx)],
        ["frequencyTX", localize LSTRING(tx)],
        ["modulation", localize LSTRING(modulation), ["FM", "NB", "AM"], ["FM", localize LSTRING(nb), localize LSTRING(am)]],
        ["encryption", localize LSTRING(encryption), [0, 1], ["PT", "CT"]],
        ["TEK", "KEY"],
        ["CTCSSTx", localize LSTRING(toneTx)],
        ["CTCSSRx", localize LSTRING(toneRx)],
        ["squelch", localize LSTRING(sql)],
        ["rxOnly", localize LSTRING(rxOnly), [false, true], _switch],
        _power
    ]};
    default {[]};
}
