#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * This function is used to make calls in acre.dll.
 * May be called from scheduled scripts: the call and the storing of its callback always happen in one go, so the answer
 * of a threaded call cannot arrive before its callback is known.
 *
 * Arguments:
 * 0: Command <STRING>
 * 1: Parameters <ANY>
 * 2: Threaded call if so uses the following arguments to handle the return (or value of 2 to do fast thread) <BOOL or NUMBER> (default: false)
 * 3: Callback code <CODE> (default: {})
 * 4: Return arguments <ANY> (default: [])
 *
 * Return Value:
 * Return from call extension (nil when using fast thread) <ANY>
 *
 * Example:
 * ["init",[]] call tre_sys_core_fnc_callExt
 *
 * Public: No
 */

if (canSuspend) exitWith {
    private _arguments = _this;
    private "_return";
    isNil { _return = _arguments call FUNC(callExt) };
    if (isNil "_return") exitWith {nil};
    _return
};

params ["_command", "_params", ["_threaded", false], ["_callBack",{}], ["_callBackArgs",[]]];

if (_threaded isEqualTo 2) exitWith {
    // callExtensionArgs has a max execution time of 1000ms
    // need to be sure callExtension will parse arg array into an expected format
#ifdef USE_DEBUG_EXTENSIONS
    ("tre_dynload" callExtension ["calla", ["z\tre\tre_x64.dll", _command] + _params]) params ["_msg", "_index"];
#else
    ("tre" callExtension [_command, _params]) params ["_msg", "_index"];
#endif
    TRACE_3("thread[new]",_command,_msg,_index);
    GVAR(threadedExtCalls) set [_index, [_callBackArgs, _callBack]];
};

private _paramsString = "";

if (IS_ARRAY(_params)) then {
    private _array = _params apply {
        private _element = _x;
        if (IS_ARRAY(_element)) then {
            (_element apply {
                if (IS_BOOL(_x)) then {
                    parseNumber _x
                } else {
                    _x
                };
            }) joinString ",";
        } else {
            if (IS_BOOL(_element)) then {
                parseNumber _element
            } else {
                _element
            };
        };
    };
    if (_array isNotEqualTo []) then { _array pushBack ""; }; //Add empty element to add a trailing comma
    _paramsString = _array joinString ",";
};

_command = format["%1:%2", _command, _paramsString];
// diag_log text format["c: %1", _command];
#ifdef USE_DEBUG_EXTENSIONS
    private _res = "tre_dynload" callExtension format["call:%1,%2", "z\tre\tre_x64.dll", _command];
#else
    private _res = "tre" callExtension _command;
#endif

// Replies are read as data and never run as code
if ((_res select [0, 1]) == "[") then {
    _res = parseSimpleArray _res;
} else {
    if (_res regexMatch "[-+]?[0-9.]+(e[-+]?[0-9]+)?/i") then {
        _res = parseNumber _res;
    } else {
        if (_res != "") then {
            ERROR_2("Unexpected reply to %1: %2",_command,_res);
        };
        _res = nil;
    };
};

if (_threaded) then {
    if (isNil "_res" || {!IS_ARRAY(_res)} || {count _res < 2}) exitWith {
        ERROR_1("No ID in the reply to %1",_command);
    };

    TRACE_1("thread[old]",_res);
    GVAR(threadedExtCalls) set [_res select 1, [_callBackArgs, _callBack]];
};

if (isNil "_res") exitWith {nil};

_res
