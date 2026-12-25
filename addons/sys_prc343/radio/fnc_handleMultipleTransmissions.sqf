#include "..\script_component.hpp"
/*
 * Author: ACRE2Team
 * Handles multiple transmissions in the "singleChannelPRR" mode. In this mode, the following parameters
 * are passed: transmitting frequency (frequencyTX), receiving frequency (frequencyRX), power and mode.
 * Depending on this parameters, the function determines if a transmission is usable by the radio or if it
 * is ignored.
 *
 * Arguments:
 * 0: Radio ID <STRING>
 * 1: Event: "handleMultipleTransmission" <STRING> (Unused)
 * 2: Event data: transmitting radio IDs <ARRAY>
 * 3: Radio data <HASH> (Unused)
 * 4: Remote <BOOL> (Unused)
 *
 * Return Value:
 * List of usable transmissions <ARRAY>
 *
 * Example:
 * ["ACRE_PRC343_ID_1", "handleMultipleTransmissions", ["ACRE_PRC343_ID_2", "ACRE_PRC343_ID_3"], [], false] call tre_sys_prc343_fnc_handleMultipleTransmissions
 *
 * Public: No
 */

params ["_radioId", "", "_radios", "", ""];

if (!([_radioId] call EFUNC(sys_radio,canUnitReceive))) exitWith { [] };

if (SCRATCH_GET_DEF(_radioId,"PTTDown",false) && !EGVAR(sys_core,fullDuplex)) exitWith { [] };
private _found = false;
private _transmissionsChanged = false;

private _lastSignalTime = SCRATCH_GET_DEF(_radioId,"lastSignalTime",diag_tickTime-2);


if (diag_tickTime - _lastSignalTime > 1) then {
    // Nothing received for over a second: whatever comes next is a new reception
    [_radioId] call EFUNC(sys_radio,resetReception);
};

SCRATCH_SET(_radioId,"lastSignalTime",diag_tickTime);

private _currentTransmissions = SCRATCH_GET(_radioId,"currentTransmissions");
if (isNil "_currentTransmissions") then {
    _currentTransmissions = [];
    SCRATCH_SET(_radioId,"currentTransmissions",_currentTransmissions);
};
private _transmissions = [];
private _sortedRadios = [];
private _okRadios = [];

private _lastSortTime = SCRATCH_GET_DEF(_radioId,"lastSortTime",diag_tickTime-4);
private _radioCache = SCRATCH_GET_DEF(_radioId,"currentTransmissionRadioCache",[]);

// Restort every 3 seconds no matter what.
if (diag_tickTime - _lastSortTime > 3) then {
    _transmissionsChanged = true;
} else {
    // Don't resort if we already resorted within the past second
    // If its been a second, lets check to see if the transmitters changed.
    //if (diag_tickTime - _lastSortTime > 1) then {
        if (_radioCache isNotEqualTo []) then {
            // Compare BOTH arrays.
            {
                if (!(_x in _radioCache)) exitWith { _transmissionsChanged = true; };
            } forEach _radios;
            if (!_transmissionsChanged) then {
                {
                    if (!(_x in _radios)) exitWith { _transmissionsChanged = true; };
                } forEach _radioCache;
            };
        } else {
            // If the cache is empty, resort.
            _transmissionsChanged = true;
        };
    //};
};

if (_transmissionsChanged) then {
    private _areAllRadiosInitialized = true;

    if ((count _radios) > 1) then {
        private _sorted = [];
        {
            _x params ["","_txID","_signalData"];
            _signalData params ["_signalPercent"];
            if (_signalData isEqualTo [0, -992]) then {_areAllRadiosInitialized = false;};

            PUSH(_sorted,[ARR_2(_signalPercent,_forEachIndex)]);
            PUSH(_transmissions,_txId);
        } forEach _radios;
        _sorted sort false; // descending order

        {
            PUSH(_sortedRadios,(_radios select (_x select 1)));
        } forEach _sorted;
    } else {
        PUSH(_transmissions,((_radios select 0) select 1));
        if (((_radios select 0) select 2) isEqualTo [0, -992]) then {_areAllRadiosInitialized = false;};
        _sortedRadios = _radios;
    };

    private _dif = _transmissions - _currentTransmissions;
    if (_dif isNotEqualTo []) then {
        _currentTransmissions = _transmissions;
        SCRATCH_SET(_radioId,"currentTransmissions",_currentTransmissions);
    };


    private _radioRxData = [_radioId, "getCurrentChannelData"] call EFUNC(sys_data,dataEvent);


    //diag_log text format["%1 NON-CACHED", diag_tickTime];
    if (HASH_GET(_radioRxData,"mode") == "singleChannelPRR") then {
        private _hearableTransmissions = [];
        private _junkTransmissions = [];
        {
            PUSH(_hearableTransmissions,_x);
        } forEach _sortedRadios;

        if (EGVAR(sys_core,interference)) then {
            if (_hearableTransmissions isNotEqualTo []) then {
                _junkTransmissions append _hearableTransmissions;
                _hearableTransmissions params ["_bestSignal"];
                (_bestSignal select 2) params ["_highestSignal", "_dbm"];
                private _newSignal = _highestSignal;
                for "_i" from 1 to (count _junkTransmissions)-1 do {
                    private _data = _junkTransmissions select _i;
                    _data params ["", "", "_signalData"];
                    _signalData params ["_signal"];
                    if (_newSignal <= 0) exitWith {
                        _newSignal = 0;
                    };
                    _newSignal = _newSignal*(1-(_signal/_newSignal));
                    if (_newSignal <= 0) exitWith {
                        _newSignal = 0;
                    };
                };
                if (_newSignal > 0) then {
                    _okRadios = [_bestSignal];
                    _bestSignal set [2, [_newSignal, _dbm + (_dbm * (1 - _newSignal / _highestSignal))]];
                } else {
                    _okRadios = [];
                };
            };
        }  else {
            _okRadios = _hearableTransmissions;
        };
    };

    if (_okRadios isNotEqualTo []) then {
        // Digital voice is clean down to about -100 and breaks up to about -107 (plugin, digitalFrameErrorRate): open
        // within that, so a weak signal is heard breaking up, key-up included, instead of nothing at all
        private _squelch = -105;
        _okRadios = [_radioId, _okRadios, _squelch, EGVAR(sys_core,interference)] call EFUNC(sys_radio,updateReception);
    } else {
        [_radioId, [], 0] call EFUNC(sys_radio,updateReception);
    };

    // Cache it
    SCRATCH_SET(_radioId,"currentTransmissionRadioCache",_okRadios);

    // Force a recalculation if data is not ready, or while the squelch is holding open on a weak signal
    if (_areAllRadiosInitialized && {SCRATCH_GET_DEF(_radioId,"rxSquelchBelowSince",-1) < 0}) then {
        SCRATCH_SET(_radioId,"lastSortTime",diag_tickTime);
    } else {
        SCRATCH_SET(_radioId,"lastSortTime",-4);
    };
} else {
    _okRadios = _radioCache;
};

_okRadios
