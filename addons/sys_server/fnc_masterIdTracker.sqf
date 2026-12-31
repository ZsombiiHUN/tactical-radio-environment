#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Searches all containers periodically to keep track of TRE items with unique IDs.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * [] call tre_sys_server_fnc_masterIdTracker
 *
 * Public: No
 */

TRACE_1("Enter","");

if (diag_tickTime > GVAR(nextSearchTime)) then {
    GVAR(doFullSearch) = true;
};

// Short-scan checks that radios are with their last associated object.
if (!GVAR(doFullSearch)) then {
    //private _start = diag_tickTime;
    private _shortSearchList = HASH_KEYS(GVAR(masterIdTable))-GVAR(unacknowledgedIds);

    // Radios by the object that had them last, to look through each of those only once
    private _mainObjects = [];
    private _idsOfObject = [];
    {
        private _mainObject = HASH_GET(GVAR(masterIdTable),_x) select 0;
        if (isNil "_mainObject") exitWith { GVAR(doFullSearch) = true; };
        private _index = _mainObjects find _mainObject;
        if (_index == -1) then {
            _index = _mainObjects pushBack _mainObject;
            _idsOfObject pushBack [];
        };
        (_idsOfObject select _index) pushBack _x;
    } forEach _shortSearchList;

    private _missing = [];
    {
        private _object = _x;
        private _ids = _idsOfObject select _forEachIndex;

        // Most radios are where they were. Only look into the bags and vests in there if one is not. The list is searched
        // as text, with the quotes around each name, as that is much quicker than going through the items.
        private _items = [];
        if (_object isKindOf "Man") then {
            _items = assignedItems _object;
            {
                _items append (getItemCargo _x select 0);
            } forEach ([uniformContainer _object, vestContainer _object, backpackContainer _object] select {!isNull _x});
        } else {
            if (!isNull _object) then { _items = getItemCargo _object select 0 };
        };
        _items = toLower str _items;
        _ids = _ids select {!((str toLower _x) in _items)};
        if (_ids isEqualTo []) then { continue };

        private _found = ([_object] call FUNC(getCarriedRadios)) apply {_x select 0};
        {
            _found pushBack toLower _x; // Rack unique ID
            private _mountedRadio = [_x] call EFUNC(sys_rack,getMountedRadio);
            if (_mountedRadio != "") then {
                _found pushBack toLower _mountedRadio; // Mounted radio unique ID
            };
        } forEach (_object getVariable [QEGVAR(sys_rack,vehicleRacks), []]);

        _missing append (_ids select {!((toLower _x) in _found)});
    } forEach _mainObjects;

    // Look for a missing radio right away. One that stays missing is looked for less often until it is collected after
    // 20 seconds or found again, instead of searching everything every second.
    if (!GVAR(doFullSearch) && {_missing isNotEqualTo []}) then {
        private _searchedRecently = diag_tickTime < GVAR(nextSearchTime) - 5;
        GVAR(doFullSearch) = !_searchedRecently || {
            (_missing findIf {
                private _mark = HASH_GET(GVAR(markedForGC),_x);
                isNil "_mark" || {time < (_mark select 1) + 3}
            }) != -1
        };
    };
};

TRACE_2("Enter masterIdTracker",GVAR(doFullSearch),GVAR(nextSearchTime));
if (GVAR(doFullSearch)) then {
    GVAR(doFullSearch) = false;

    TRACE_1("Spawned master container search","");

    private _idTable = HASH_CREATE;
    private _idList = [];
    private _duplicateIdTable = HASH_CREATE;
    private _searchObjects = [];
    _searchObjects append allPlayers;
    _searchObjects append allUnits;
    _searchObjects append allDead;
    _searchObjects append vehicles;
    _searchObjects append (allMissionObjects "WeaponHolder");
    _searchObjects append (agents apply {agent _x}); // Agents (e.g. ambient civilians) are not in allUnits

    _searchObjects = _searchObjects arrayIntersect _searchObjects; // Ensure nothing gets searched twice.
    private _cfgWeapons = configFile >> "CfgWeapons";
    {
        private _mainObject = _x;
        {
            _x params ["_item", "_object"];
            if (_item call EFUNC(sys_radio,isUniqueRadio)) then {
                if (_idList pushBackUnique _item != -1) then { // Add to ID list and this condition returns true if it was not present in the _idList.
                    HASH_SET(_idTable,_item,[ARR_2(_mainObject,_object)]);
                } else { // Already present in _idList
                    private _duplicateIdList = [];
                    if (!HASH_HASKEY(_duplicateIdTable,_item)) then {
                        HASH_SET(_duplicateIdTable,_item,_duplicateIdList);
                    } else {
                        _duplicateIdList = HASH_GET(_duplicateIdTable,_item);
                    };
                    _duplicateIdList pushBack [_mainObject, _object];
                };
            };
        } forEach ([_mainObject] call FUNC(getCarriedRadios));
    } forEach _searchObjects;
    // VEHICLE RACKS
    {

        if (getNumber (configOf _x >> "acre_isUnique") == 1) then {
            private _rackId = toLower typeOf _x;
            private _vehicle = _x getVariable [QEGVAR(sys_rack,rackVehicle), objNull];
            private _mainObject = _x;
            if (isNull _vehicle || {!alive _vehicle}) then {
                deleteVehicle _x; // Acre racks should always be attached to something.
            } else {
                _mainObject = _vehicle;
                if (_idList pushBackUnique _rackId != -1) then { // Add to ID list and this condition returns true if it was not present in the _idList.
                    HASH_SET(_idTable,_rackId,[ARR_2(_mainObject,_x)]);
                } else { // Already present in _idList
                    private _duplicateIdList = [];
                    if (!HASH_HASKEY(_duplicateIdTable,_rackId)) then {
                        HASH_SET(_duplicateIdTable,_rackId,_duplicateIdList);
                    } else {
                        _duplicateIdList = HASH_GET(_duplicateIdTable,_rackId);
                    };
                    _duplicateIdList pushBack [_mainObject, _x];
                };
               //Mounted Radio
                private _mountedRadio = toLower ([_rackId] call EFUNC(sys_rack,getMountedRadio));
                if (_mountedRadio != "") then { // Radio is mounted.
                    if (getNumber (_cfgWeapons >> _mountedRadio >> "acre_isUnique") == 1) then {
                        if (_idList pushBackUnique _mountedRadio != -1) then { // Add to ID list and this condition returns true if it was not present in the _idList.
                            HASH_SET(_idTable,_mountedRadio,[ARR_2(_mainObject,_x)]);
                        } else { // Already present in _idList
                            private _duplicateIdList = [];
                            if (!HASH_HASKEY(_duplicateIdTable,_mountedRadio)) then {
                                HASH_SET(_duplicateIdTable,_mountedRadio,_duplicateIdList);
                            } else {
                                _duplicateIdList = HASH_GET(_duplicateIdTable,_mountedRadio);
                            };
                            _duplicateIdList pushBack [_mainObject, _x];
                        };
                    };
                };
            };
        };
    } forEach (nearestObjects [[-1000,-1000], ["ACRE_baseRack"], 1, true]);

    {
        private _key = _x;
        if (HASH_HASKEY(GVAR(masterIdTable),_key)) then {
            HASH_SET(_idTable,_key,HASH_GET(GVAR(masterIdTable),_key));
        } else {
            private _time = HASH_GET(GVAR(unacknowledgedTable),_key);

            if (time > _time + 10) then { // Allow 10 seconds before indiciating it is unacknowledged.
                #ifdef DEBUG_MODE_FULL
                    acre_player sideChat format["%1 TRE WARNING: Unacknowledged key not found in masterIdTable (%2)", diag_tickTime, _key];
                #endif
                WARNING_1("Unacknowledged key not found in masterIdTable (%1)",_key);
                if (time > _time + 60) then { // Free up the ID after if it remains unclaimed after 60 seconds.
                    // Cleanup unacknowledge ID.
                    WARNING_1("Releasing unacknowledged key (%1)",_key);
                    GVAR(unacknowledgedIds) deleteAt (GVAR(unacknowledgedIds) find _key);
                    GVAR(masterIdList) deleteAt (GVAR(masterIdList) find _key);
                    HASH_REM(GVAR(unacknowledgedTable),_key);

                    private _baseRadio = [_key] call EFUNC(sys_radio,getRadioBaseClassname);
                    private _idNumber = getNumber (configFile >> "CfgWeapons" >> _key >> "acre_uniqueId");
                    private _keyIndex = (GVAR(radioIdMap) select 0) find (toLower _baseRadio);
                    if (_keyIndex != -1) then {
                        private _newIds = (GVAR(radioIdMap) select 1) select _keyIndex;
                        _newIds deleteAt (_newIds find _idNumber);
                        (GVAR(radioIdMap) select 1) set [_keyIndex, _newIds];
                    };
                };
            };
        };
    } forEach GVAR(unacknowledgedIds);

    // A radio that is just being moved can be in two places for a moment, and replacing it would change its ID. So only
    // duplicates that are still there after 2 seconds are replaced.
    private _suspects = GVAR(suspectedDuplicates);
    GVAR(suspectedDuplicates) = createHashMap;
    {
        private _key = _x;
        private _duplicates = HASH_GET(_duplicateIdTable,_key);
        private _firstFound = HASH_GET(_idTable,_key);

        private _players = allPlayers;
        // firstFound is always a player if a player has the item.
        if ((_firstFound select 0) in _players) then {
            private _firstSeen = _suspects getOrDefault [_key, diag_tickTime];
            if (diag_tickTime < _firstSeen + 2) then {
                GVAR(suspectedDuplicates) set [_key, _firstSeen];
                continue;
            };

            private _baseRadio = [_key] call EFUNC(sys_radio,getRadioBaseClassname);
            //Only collect firstFound if there are non-player objects with IDs as well.
            if ({!((_x select 0) in _players)} count _duplicates > 0) then {
                [(_firstFound select 0), _baseRadio, QEGVAR(sys_radio,returnRadioId), _key] call FUNC(onGetRadioId);
                WARNING_2("Duplicate radio ID found! Attempting replace of (%1 - %2)",name (_firstFound select 0),_key);
            };

            // Replace all duplicates that other players have.
            {
               private _data = _x;
               if ((_data select 0) in _players) then {
                   [(_data select 0), _baseRadio, QEGVAR(sys_radio,returnRadioId), _key] call FUNC(onGetRadioId);
                   WARNING_2("Duplicate radio ID found! Attempting replace of (%1 - %2)",name (_data select 0),_key);
               };
           } forEach _duplicates;
        };
    } forEach HASH_KEYS(_duplicateIdTable);
    // A radio that was missing but has been found again is no longer a candidate for collection. Without this its
    // mark stayed, and the next time the radio was missed for a moment (e.g. while it moved from a crate to a player)
    // it was collected at once: no intent message, no chance for the owner to claim it, no grace period. The owner's
    // radio then came back with a new ID and the preset's default channel. A mark that an owner claimed within the
    // last 20 s is kept: that client keeps sending its claim and removes the mark itself once it loses the radio.
    {
        if (HASH_HASKEY(_idTable,_x)) then {
            private _mark = HASH_GET(GVAR(markedForGC),_x);
            if (time > (_mark select 0) + 20) then {
                HASH_REM(GVAR(markedForGC),_x);
            };
        };
    } forEach HASH_KEYS(GVAR(markedForGC));

    private _unaccountedForIds = HASH_KEYS(GVAR(masterIdTable)) - HASH_KEYS(_idTable) - GVAR(unacknowledgedIds);
    {
        private _radio = _x;

        // GC handle
        if (HASH_HASKEY(GVAR(markedForGC),_radio)) then {
            private _value = HASH_GET(GVAR(markedForGC),_radio);
            _value params ["_timeMessage","_timeGC","_object"];

            if (time > _timeMessage + 20 && {time > _timeGC + 20}) then { // GC
                #ifdef DEBUG_MODE_FULL
                    acre_player sideChat "Collecting Unaccounted";
                    TRACE_1("Collecting",_radio);
                #endif
                [_radio] call FUNC(collect);
            } else {
                HASH_SET(_idTable,_radio,[ARR_2(_object,_object)]);
            };
        } else {
            [_radio] call FUNC(sendIntentToGarbageCollect);
            // Act as if nothing has happened just yet.
            if (HASH_HASKEY(GVAR(masterIdTable),_radio)) then {
                HASH_SET(_idTable,_radio,HASH_GET(GVAR(masterIdTable),_radio));
            };
        };
    } forEach _unaccountedForIds;

    private _toUpdate = [];
    {
        private _key = _x;
        private _value = HASH_GET(_idTable,_key);

        if (HASH_HASKEY(GVAR(masterIdTable),_key)) then {
            private _currentEntry = HASH_GET(GVAR(masterIdTable),_key);
            if (_value isNotEqualTo _currentEntry) then {
                _toUpdate pushBack [_key, _value];
            };
        } else {
            #ifdef DEBUG_MODE_FULL
                acre_player sideChat format["%1 TRE WARNING: Id object relation created independently of unique ID creation process (%2)", diag_tickTime, _key];
            #endif
            WARNING_1("Id object relation created independently of unique ID creation process (%1)!",_key);
            _toUpdate pushBack [_key, _value];
        };
    } forEach ((HASH_KEYS(_idTable)) - GVAR(unacknowledgedIds));

    if (_toUpdate isNotEqualTo []) then {
        #ifdef DEBUG_MODE_FULL
            TRACE_1("calling updateIdObjects",_toUpdate);
            acre_player sideChat "Calling updateIdObjects";
        #endif
        ["acre_updateIdObjects", _toUpdate] call CALLSTACK(CBA_fnc_globalEvent);
    };
    GVAR(masterIdTable) = _idTable;
    GVAR(nextSearchTime) = diag_tickTime + ([10, 2.5] select (count GVAR(suspectedDuplicates) > 0));

    TRACE_1("COMPLETE crate search",GVAR(nextSearchTime));

};
//private _end = diag_tickTime;
