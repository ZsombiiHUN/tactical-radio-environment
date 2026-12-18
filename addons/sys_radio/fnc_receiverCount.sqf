#include "script_component.hpp"
/*
 * Author: TRE contributors
 * Number of receivers of a radio: CfgAcreComponents tre_receivers of its base class (1 when not set). A radio with
 * more than one receiver (a multi-channel radio such as the AN/PRC-163) monitors several channels at once:
 * - its data interface has getReceiveChannelData (channel data of every receiver, [] for a receiver that cannot
 *   receive) and getTransmitChannel (channel being transmitted on, -1 when not transmitting);
 * - its handleMultipleTransmissions returns a 5th element per heard transmission: [volume, ear, label] of the
 *   receiver that heard it (see fnc_filterTransmissions);
 * - its handlePTTDown gets the receiver to transmit on ([index], or [] for the focused one) from the
 *   "Multi-channel radio PTT" keys;
 * - the voice start message carries the transmit channel ("<radio ID>~<channel>", fnc_decodeRadioId), so other
 *   players match the right channel.
 *
 * Arguments:
 * 0: Radio ID or base class <STRING>
 *
 * Return Value:
 * Number of receivers <NUMBER>
 *
 * Example:
 * ["ACRE_PRC163_ID_1"] call tre_sys_radio_fnc_receiverCount
 *
 * Public: Yes
 */

params [["_radioId", "", [""]]];

private _baseClass = [_radioId] call FUNC(getRadioBaseClassname);
private _count = GVAR(receiverCounts) get _baseClass;
if (isNil "_count") then {
    _count = 1 max getNumber (configFile >> "CfgAcreComponents" >> _baseClass >> "tre_receivers");
    GVAR(receiverCounts) set [_baseClass, _count];
};
_count
