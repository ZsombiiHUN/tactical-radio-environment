#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Checks if radio is for headset use (CfgWeapons tre_gesture = "headset").
 *
 * Arguments:
 * 0: Base radio classname <STRING>
 *
 * Return Value:
 * True if headset, false if vest <BOOL>
 *
 * Example:
 * ["ACRE_PRC343"] call tre_sys_gesture_fnc_isHeadsetRadio
 *
 * Public: No
 */

params ["_radio"];

// CfgWeapons tre_gesture of the radio: "headset" (helmet gesture) or "vest" (default)
getText (configFile >> "CfgWeapons" >> _radio >> "tre_gesture") == "headset"
