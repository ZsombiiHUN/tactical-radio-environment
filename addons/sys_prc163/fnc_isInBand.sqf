#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Whether a channel (R/T) of the AN/PRC-163 can work on a frequency. With the "AN/PRC-163 band limits" setting
 * each channel has its real bands (CfgAcreComponents tre_receiverBands, L3Harris data sheet): channel 1 VHF low,
 * VHF high and UHF, channel 2 UHF only. Without it every channel covers the radio's whole range (30-512 MHz).
 * The real channel 2 also has the L and S bands (1300-2600 MHz): TRE has no antenna model up there yet.
 *
 * Arguments:
 * 0: Channel (zero-based) <NUMBER>
 * 1: Frequency (MHz) <NUMBER>
 *
 * Return Value:
 * In band <BOOL>
 *
 * Example:
 * [1, 243] call tre_sys_prc163_fnc_isInBand
 *
 * Public: No
 */

params ["_index", "_frequency"];

private _bands = if (GVAR(bandLimits)) then {
    (GVAR(receiverBands) param [_index, []])
} else {
    [GVAR(radioBand)]
};
_bands findIf {_frequency >= (_x select 0) && {_frequency <= (_x select 1)}} != -1
