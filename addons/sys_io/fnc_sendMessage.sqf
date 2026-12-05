#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Queues a message for the TeamSpeak plugin. Queued messages are handed to the ACRE2Arma extension
 * in one batch per frame by acre_sys_io_fnc_flushMessages, keeping their order.
 *
 * Arguments:
 * 0: Message <STRING>
 *
 * Return Value:
 * Successful Queueing <BOOL>
 *
 * Example:
 * ["getPluginVersion:,"] call acre_sys_io_fnc_sendMessage
 *
 * Public: No
 */

if (GVAR(pipeCode) != "1") exitWith { false };

GVAR(outbox) pushBack _this;

true
