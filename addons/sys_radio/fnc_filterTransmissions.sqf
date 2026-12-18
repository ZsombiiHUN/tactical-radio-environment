#include "script_component.hpp"
/*
 * Author: ACRE2Team, TRE contributors
 * The reception logic shared by the radios' handleMultipleTransmissions: which of the transmissions reaching a
 * receiver can be heard. Single channel mode: modulation, encryption (TEK and traffic rate), CTCSS tone, the
 * interference of the other transmissions on the frequency, then the squelch (fnc_updateReception). Results are
 * cached per receiver and recomputed when the transmitters change, every 3 seconds, or while a signal is not ready.
 *
 * A radio with one receiver calls it with its radio ID as receiver key. A radio with several receivers
 * (CfgAcreComponents tre_receivers > 1) calls it once per receiver, each with its own key (for example
 * "ACRE_PRC163_ID_1#rx1") and only the transmissions on that receiver's frequency: every key keeps its own
 * squelch, receive sounds and cache, the radio ID keeps the sounds, volume and permissions of the physical radio.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Transmissions reaching the radio, [unit, transmitting radio ID, [signal 0..1, dBm], plugin params] <ARRAY>
 * 2: Channel data of the receiver (HASH, as getCurrentChannelData returns it) <HASH>
 * 3: Squelch level (dBm), a weaker signal is not heard <NUMBER>
 * 4: Receiver key <STRING> (default: radio ID)
 * 5: Receive sounds: [volume (0..1, after the radio's volume curve), ear (-1, 0, 1)], [] for the radio's own
 *    <ARRAY> (default: [])
 *
 * Return Value:
 * Hearable transmissions, in the format of argument 1 <ARRAY>
 *
 * Example:
 * [_radioId, _radios, _rxData, -116 + 3] call tre_sys_radio_fnc_filterTransmissions
 *
 * Public: No
 */

params ["_radioId", "_radios", "_radioRxData", "_squelch", ["_receiver", ""], ["_rxAudio", []]];
if (_receiver == "") then {_receiver = _radioId};
if (_receiver != _radioId) then {
    SCRATCH_SET(_receiver,"rxAudio",_rxAudio);
};

private _transmissionsChanged = false;

private _lastSignalTime = SCRATCH_GET_DEF(_receiver,"lastSignalTime",diag_tickTime-2);
if (diag_tickTime - _lastSignalTime > 1) then {
    // Nothing received for over a second: whatever comes next is a new reception
    [_receiver] call FUNC(resetReception);
};
SCRATCH_SET(_receiver,"lastSignalTime",diag_tickTime);

private _currentTransmissions = SCRATCH_GET(_receiver,"currentTransmissions");
if (isNil "_currentTransmissions") then {
    _currentTransmissions = [];
    SCRATCH_SET(_receiver,"currentTransmissions",_currentTransmissions);
};
private _transmissions = [];
private _sortedRadios = [];
private _okRadios = [];

private _lastSortTime = SCRATCH_GET_DEF(_receiver,"lastSortTime",diag_tickTime-4);
private _radioCache = SCRATCH_GET_DEF(_receiver,"currentTransmissionRadioCache",[]);
private _lastChannel = SCRATCH_GET_DEF(_receiver,"rxChannelCache",[]);
private _channelKey = [HASH_GET(_radioRxData,"frequencyRX"), HASH_GET(_radioRxData,"mode")];

// Resort every 3 seconds no matter what, and at once when the receiver was retuned
if (diag_tickTime - _lastSortTime > 3 || {_channelKey isNotEqualTo _lastChannel}) then {
    _transmissionsChanged = true;
} else {
    if (_radioCache isNotEqualTo []) then {
        // Compare BOTH arrays.
        {
            if !(_x in _radioCache) exitWith { _transmissionsChanged = true; };
        } forEach _radios;
        if (!_transmissionsChanged) then {
            {
                if !(_x in _radios) exitWith { _transmissionsChanged = true; };
            } forEach _radioCache;
        };
    } else {
        // If the cache is empty, resort.
        _transmissionsChanged = true;
    };
};

if (!_transmissionsChanged) exitWith { _radioCache };

SCRATCH_SET(_receiver,"rxChannelCache",_channelKey);
private _areAllRadiosInitialized = true;

if ((count _radios) > 1) then {
    private _sorted = [];
    {
        _x params ["", "_txId", "_signalData"];
        _signalData params ["_signalPercent"];
        if (_signalData isEqualTo [0, -992]) then {_areAllRadiosInitialized = false;};
        _sorted pushBack [_signalPercent, _forEachIndex];
        _transmissions pushBack _txId;
    } forEach _radios;
    _sorted sort false; // descending order
    {
        _sortedRadios pushBack (_radios select (_x select 1));
    } forEach _sorted;
} else {
    if (_radios isNotEqualTo []) then {
        _transmissions pushBack ((_radios select 0) select 1);
        if (((_radios select 0) select 2) isEqualTo [0, -992]) then {_areAllRadiosInitialized = false;};
    };
    _sortedRadios = _radios;
};

if ((_transmissions - _currentTransmissions) isNotEqualTo []) then {
    _currentTransmissions = _transmissions;
    SCRATCH_SET(_receiver,"currentTransmissions",_currentTransmissions);
};

if (HASH_GET(_radioRxData,"mode") == "singleChannel") then {
    private _hearableTransmissions = [];
    private _junkTransmissions = [];
    {
        private _radioTxData = [_x select 1, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent);
        private _modulation = HASH_GET(_radioRxData,"modulation");
        private _hearable = false;
        if (_modulation == HASH_GET(_radioTxData,"modulation")) then {
            private _rxCrypto = HASH_GET(_radioRxData,"encryption");
            private _txCrypto = HASH_GET(_radioTxData,"encryption");
            if (_rxCrypto == 1 && {_txCrypto == 1}) then {
                _hearable = HASH_GET(_radioRxData,"TEK") == HASH_GET(_radioTxData,"TEK")
                    && {HASH_GET(_radioRxData,"trafficRate") == HASH_GET(_radioTxData,"trafficRate")};
            } else {
                if (_rxCrypto == 0 && {_txCrypto == 0}) then {
                    if (_modulation == "FM" || {_modulation == "NB"}) then {
                        private _tone = HASH_GET(_radioRxData,"CTCSSRx");
                        _hearable = isNil "_tone" || {_tone == 0} || {_tone == HASH_GET(_radioTxData,"CTCSSTx")};
                    } else {
                        _hearable = _modulation == "AM";
                    };
                };
            };
        };
        if (_hearable) then {
            _hearableTransmissions pushBack _x;
        } else {
            _junkTransmissions pushBack _x;
        };
    } forEach _sortedRadios;

    if (EGVAR(sys_core,interference)) then {
        if (_hearableTransmissions isNotEqualTo []) then {
            _junkTransmissions = _hearableTransmissions + _junkTransmissions;
            _hearableTransmissions params ["_bestSignal"];
            (_bestSignal select 2) params ["_highestSignal", "_dbm"];
            private _newSignal = _highestSignal;
            for "_i" from 1 to (count _junkTransmissions) - 1 do {
                ((_junkTransmissions select _i) select 2) params ["_signal"];
                if (_newSignal <= 0) exitWith {
                    _newSignal = 0;
                };
                _newSignal = _newSignal * (1 - (_signal / _newSignal));
                if (_newSignal <= 0) exitWith {
                    _newSignal = 0;
                };
            };
            if (_newSignal > 0) then {
                // A copy: other receivers of the same radio share the transmission arrays
                _bestSignal = +_bestSignal;
                _bestSignal set [2, [_newSignal, _dbm + _dbm * (1 - (_newSignal / _highestSignal))]];
                _okRadios = [_bestSignal];
            };
        };
    } else {
        _okRadios = _hearableTransmissions;
    };
};

if (_okRadios isNotEqualTo []) then {
    ((_okRadios select 0) select 2) params ["_signalPercent"];
    _okRadios = [_radioId, _okRadios, _squelch, true, _receiver] call FUNC(updateReception);
    SCRATCH_SET(_receiver,"receivingSignal",_signalPercent);
} else {
    [_radioId, [], 0, true, _receiver] call FUNC(updateReception);
    SCRATCH_SET(_receiver,"receivingSignal",0);
};

SCRATCH_SET(_receiver,"currentTransmissionRadioCache",_okRadios);

// Force a recalculation if data is not ready, or while the squelch is holding open on a weak signal
if (_areAllRadiosInitialized && {SCRATCH_GET_DEF(_receiver,"rxSquelchBelowSince",-1) < 0}) then {
    SCRATCH_SET(_receiver,"lastSortTime",diag_tickTime);
} else {
    SCRATCH_SET(_receiver,"lastSortTime",-4);
};

_okRadios
