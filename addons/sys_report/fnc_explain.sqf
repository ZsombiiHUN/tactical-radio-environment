#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Plain explanation of a result code of fnc_checkLink. English on purpose: the report is read by whoever helps.
 *
 * Arguments:
 * 0: Code <STRING>
 *
 * Return Value:
 * Explanation <STRING>
 *
 * Example:
 * ["frequency"] call tre_sys_report_fnc_explain
 *
 * Public: No
 */

params ["_code"];

switch (_code) do {
    case "heard": { "Heard." };
    case "volume": { "Received, but the radio's volume or TRE's radio volume is at zero." };
    case "weak": { "Too weak: the signal is below the radio's squelch (distance, hills, buildings, lying down or a closed vehicle)." };
    case "interference": { "Blocked by another transmission on the same frequency at the same time." };
    case "tone": { "Same frequency, but the CTCSS tones differ: the sender's TX tone must be the listener's RX tone." };
    case "key": { "Both encrypted, but with a different key or traffic rate." };
    case "encryption": { "One radio is encrypted, the other is plain." };
    case "modulation": { "Different modulation (FM/AM)." };
    case "busy": { "The listener was transmitting on this radio at the same time." };
    case "calculating": { "Too short: the signal was not calculated yet." };
    case "notProcessed": { "Settings match and the radio is on, but TRE did not process it. This looks like a TRE bug." };
    case "underwater": { "The listener was under water." };
    case "senderBlocked": { "The sender is blocked from the radio (dead, unconscious, restrained, under water or muted by a mod)." };
    case "off": { "The listener's radio is switched off." };
    case "frequency": { "Not on the listener's frequency: the sender's TX must be exactly the listener's RX." };
    case "mode": { "The two radios work in different modes and cannot talk to each other." };
    case "noChannel": { "The listener's radio has no usable channel." };
    case "noRadio": { "The listener had no radio." };
    case "unknownRadio": { "The listener's game does not know the sender's radio. This looks like a TRE bug." };
    default { "Too short to tell." };
}
