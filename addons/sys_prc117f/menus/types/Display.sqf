#include "..\..\script_component.hpp"
/*
 * Author: ACRE2Team
 * SHORT DESCRIPTION
 *
 * Arguments:
 * 0: ARGUMENT ONE <TYPE>
 * 1: ARGUMENT TWO <TYPE>
 *
 * Return Value:
 * RETURN VALUE <TYPE>
 *
 * Example:
 * [ARGUMENTS] call acre_COMPONENT_fnc_FUNCTIONNAME
 *
 * Public: No
 */

#define GET_RADIO_VALUE(x) [x] call FUNC(CURRENT_RADIO_VALUE)

// The next channel in the given direction that is active in the list, with the encryption of the current one. Stays on the
// current channel when no other is active.
DFUNC(nextActiveChannel) = {
    params ["_direction"];

    private _currentChannel = ["getCurrentChannel"] call GUI_DATA_EVENT;
    private _channels = GET_STATE("channels");
    private _count = 99 min count _channels; // presets 1 to 99
    private _channelNumber = _currentChannel;
    for "_i" from 1 to _count - 1 do {
        _channelNumber = (_channelNumber + _direction + _count) mod _count;
        private _candidate = HASHLIST_SELECT(_channels,_channelNumber);
        if (HASH_GET(_candidate,"active") isNotEqualTo false) exitWith {
            private _encryption = GET_RADIO_VALUE("encryption");
            private _channel = [GVAR(currentRadioId), _channelNumber] call FUNC(getChannelDataInternal);
            HASH_SET(_channel,"encryption",_encryption);
            HASHLIST_SET(_channels,_channelNumber,_channel);
            SET_STATE("channels",_channels);
        };
        if (_i == _count - 1) then {_channelNumber = _currentChannel};
    };
    _channelNumber
};

DFUNC(onButtonPress_Display) = {

    TRACE_1("onButtonPress_Display",_this);
    params ["_menu", "_event"];

    private _currentSelection = GET_STATE_DEF("menuSelection",0);
    switch (_event select 0) do {
        case 'PRE_UP': {     // OPT
            private _channelNumber = [1] call FUNC(nextActiveChannel);

            ["setCurrentChannel", _channelNumber] call GUI_DATA_EVENT;

            [MENU_SUBMENUS_ITEM(_menu,_currentSelection)] call CALLSTACK(FUNC(renderMenu_Static));
        };
        case 'PRE_DOWN': { // PGM
            private _channelNumber = [-1] call FUNC(nextActiveChannel);

            ["setCurrentChannel", _channelNumber] call GUI_DATA_EVENT;

            [MENU_SUBMENUS_ITEM(_menu,_currentSelection)] call CALLSTACK(FUNC(renderMenu_Static));
        };
        case '4': {     // SQ
            ["SQ"] call FUNC(changeMenu);
        };
        case '7': {     // OPT
            ["OPT"] call FUNC(changeMenu);
        };
        case '8': { // PGM
            ["PGM"] call FUNC(changeMenu);
        };
        case '0': {
            TRACE_2("Cycling display",_currentSelection,(count MENU_SUBMENUS(_menu)));
            [MENU_SUBMENUS_ITEM(_menu,_currentSelection)] call FUNC(callCompleteFunctor);

            if (_currentSelection+1 >= (count MENU_SUBMENUS(_menu))) then {
                _currentSelection = 0;
            } else {
                _currentSelection = _currentSelection + 1;
            };

            SET_STATE("menuSelection",_currentSelection);
            [MENU_SUBMENUS_ITEM(_menu,_currentSelection)] call FUNC(callEntryFunctor);
            [MENU_SUBMENUS_ITEM(_menu,_currentSelection)] call FUNC(renderMenu_Static);
        };
        default {
            // Pass the button press along to the child menu
            [MENU_SUBMENUS_ITEM(_menu,_currentSelection)] call FUNC(onButtonPress_Static);
        };
    };

    false
};

DFUNC(renderMenu_Display) = {
    TRACE_1("renderMenu_Display",_this);
    params ["_menu"]; // the menu to render is passed
    private _displaySet = MENU_SUBMENUS(_menu);


    private _currentSelection = GET_STATE_DEF("menuSelection",0);
    private _currentDisplay = MENU_SUBMENUS_ITEM(_menu,_currentSelection);

    // A display set has a set of children STATIC displays, which are rendered and canFire
    // be swaped with the 'NEXT' circly button thingy
    private _entry = SCRATCH_GET_DEF(GVAR(currentRadioId),"menuEntry",false);
    if (_entry) then {
        [_currentDisplay] call FUNC(callEntryFunctor);
    };

    [_currentDisplay, _menu] call FUNC(renderMenu);

};
