#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * PFH to monitor the local player inventory for changes.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_radio_fnc_monitorRadiosPFH
 *
 * Public: No
 */

if (!alive acre_player || side group acre_player == sideLogic || EGVAR(sys_core,arsenalOpen)) exitWith {};

private _weapons = [acre_player] call EFUNC(sys_core,getGear);

// Handle ItemRadioAcreFlagged - This is a dummy ItemRadio that allows the player to continue using ingame text chat.

if (!ACRE_HOLD_OFF_ITEMRADIO_CHECK && {!("ItemRadio" in _weapons)} && {!("ItemRadioAcreFlagged" in _weapons)}) then {
    acre_player linkItem "ItemRadioAcreFlagged"; // Only ItemRadio/ItemRadioAcreFlagged can be in the linked item slot for Radios.
} else {
    if (!ACRE_HOLD_OFF_ITEMRADIO_CHECK && {"ItemRadioAcreFlagged" in _weapons} && {!("ItemRadioAcreFlagged" in (assignedItems acre_player))}) then {
        acre_player assignItem "ItemRadioAcreFlagged";
    };
};

if ("ItemRadioAcreFlagged" in _weapons) then {
    // Only allow 1 ItemRadioAcreFlagged
    private _flaggedCount = {_x == "ItemRadioAcreFlagged"} count _weapons;

    if (_flaggedCount > 1) then {
        for "_i" from 1 to (_flaggedCount - 1) do {
            [acre_player, "ItemRadioAcreFlagged"] call EFUNC(sys_core,removeGear);
        };
        acre_player assignItem "ItemRadioAcreFlagged";
    };
};

// The answer got lost, or came back for another unit (respawn, Zeus): ask again
if (GVAR(requestingNewId) && {diag_tickTime > GVAR(newIdRequestTime) + RADIO_ID_TIMEOUT}) then {
    WARNING("No answer to the request for a radio ID, asking again");
    GVAR(requestingNewId) = false;
};

private _fnc_requestId = {
    params ["_radio"];
    // The server had none left a moment ago
    if (diag_tickTime < (GVAR(noRadioIds) getOrDefault [toLower _radio, -RADIO_ID_RETRY]) + RADIO_ID_RETRY) exitWith {};
    GVAR(requestingNewId) = true;
    GVAR(newIdRequestTime) = diag_tickTime;
    ["acre_getRadioId", [acre_player, _radio, QGVAR(returnRadioId), "", clientOwner]] call CALLSTACK(CBA_fnc_serverEvent);
    TRACE_1("Getting ID for",_radio);
};

// The whole inventory is read on every pass: only new requests wait for the last answer
private _currentUniqueItems = [];
{
    private _radio = _x;
    private _hasUnique = _radio call EFUNC(sys_radio,isBaseClassRadio);

    if (_radio == "ItemRadio") then {
        if (GVAR(requestingNewId)) exitWith {};
        private _defaultRadio = GVAR(defaultRadio);
        if (_defaultRadio != "") then {
            // Replace vanilla radio item
            _radio = _defaultRadio;
            [acre_player, "ItemRadio", _radio] call EFUNC(sys_core,replaceGear);
            [_radio] call _fnc_requestId;
        } else {
            // Vanilla radio item replacement disabled, simply remove it.
            [acre_player, "ItemRadio"] call EFUNC(sys_core,removeGear);
            TRACE_1("Removing ItemRadio",_radio);
        };
    } else {
        if (_hasUnique && {!GVAR(requestingNewId)}) then {
            [_radio] call _fnc_requestId;
        };
    };

    private _isUnique = _radio call EFUNC(sys_radio,isUniqueRadio);
    if (_isUnique) then {
        if !([_radio] call EFUNC(sys_data,isRadioInitialized)) then {
            WARNING_1("%1 was found in personal inventory but is uninitialized! Trying to collect new ID.",_radio);
            private _baseRadio = BASECLASS(_radio);
            [acre_player, _radio, _baseRadio] call EFUNC(sys_core,replaceGear);
        } else {
            _currentUniqueItems pushBack _radio;
        };
    };
} forEach _weapons;

//_dif = (GVAR(oldUniqueItemList) + _currentUniqueItems) - (GVAR(oldUniqueItemList) arrayIntersect _currentUniqueItems); same speed..
private _dif1 = GVAR(oldUniqueItemList) - _currentUniqueItems;
private _dif2 = _currentUniqueItems - GVAR(oldUniqueItemList);
private _dif = _dif1 + _dif2;
if (_dif isNotEqualTo []) then {
    // The active radio stays the same as long as the player still has it, wherever it is
    private _activeLost = (_dif1 findIf {_x == ACRE_ACTIVE_RADIO}) != -1;
    if ((_activeLost || {_dif2 isNotEqualTo []}) && {!([_currentUniqueItems] call FUNC(hasActiveRadio))}) then {
        if (_activeLost && {ACRE_ACTIVE_RADIO == ACRE_BROADCASTING_RADIOID}) then {
            // simulate a key up event to end the current transmission
            [] call EFUNC(sys_core,handleMultiPttKeyPressUp);
        };
        [(_currentUniqueItems - ACRE_EXTERNALLY_USED_PERSONAL_RADIOS) param [0, ""]] call EFUNC(sys_radio,setActiveRadio);
    };

    if (ACRE_HOLD_OFF_ITEMRADIO_CHECK) then {
        ACRE_HOLD_OFF_ITEMRADIO_CHECK = false;
        acre_player assignItem "ItemRadioAcreFlagged";
    };

    // Not while remote controlling another unit: the player still has the own radios then
    if (acre_player isEqualTo player) then {
        {GVAR(radioSlots) deleteAt _x} forEach _dif1;
        {[_x] call FUNC(radioSlot)} forEach _dif2;
        [_currentUniqueItems] call FUNC(restorePTT);
    };

    // Update the radio list
    acre_player setVariable [QEGVAR(sys_data,radioIdList), _currentUniqueItems, true];
};

GVAR(oldUniqueItemList) = _currentUniqueItems;

    // if (!("ItemRadioAcreFlagged" in (assignedItems acre_player))) then { acre_player assignItem "ItemRadioAcreFlagged" };
