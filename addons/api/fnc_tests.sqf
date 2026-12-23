#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * This function is used to test the API functions. Test results will be outputted to the global variable tre_api_testResults.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * None
 *
 * Example:
 * call compile preprocessFileLineNumbers "z\tre\addons\api\fnc_tests.sqf"
 *
 * Public: No
 */

GVAR(testResults) = [];
private ["_test"];

#define ASSERT_BOOL(val1,val2) (val1 isEqualTo val2)
#define ASSERT_STRING(val1,val2) (val1 == val2)
#define ASSERT_TYPE(val1,val2) (val2 isEqualType val1)
#define PASS(fncName) PUSH(GVAR(testResults),[ARR_2(QUOTE(fncName),true)])
#define FAIL(fncName) PUSH(GVAR(testResults),[ARR_2(QUOTE(fncName),false)])


/*
tre_api_fnc_getBaseRadio
parameters: radioId string
return: parent class string
*/
_test = ["ACRE_PRC343_ID_1"] call EFUNC(api,getBaseRadio);
if (ASSERT_STRING(_test,"ACRE_PRC343")) then {
    PASS(tre_api_fnc_getBaseRadio);
} else {
    FAIL(tre_api_fnc_getBaseRadio);
};

/*
tre_api_fnc_getBaseRadio
parameters: radioId string
return: parent class string
*/
_test = [player, "ACRE_PRC343"] call EFUNC(api,hasKindOfRadio);
if (ASSERT_BOOL(_test,true)) then {
    PASS(tre_api_fnc_hasKindOfradio);
} else {
    FAIL(tre_api_fnc_hasKindOfRadio);
};

/*
tre_api_fnc_getCurrentRadio
parameters: none
return: radioId string
*/
_test = [] call EFUNC(api,getCurrentRadio);
if (ASSERT_TYPE(_test,"")) then {
    PASS(tre_api_fnc_getCurrentRadio);
} else {
    FAIL(tre_api_fnc_getCurrentRadio);
};

/*
tre_api_fnc_getCurrentRadioList
parameters: none
return: array of radioIds
*/
_test = [] call EFUNC(api,getCurrentRadioList);
if (ASSERT_TYPE(_test,[])) then {
    PASS(tre_api_fnc_getCurrentRadioList);
} else {
    FAIL(tre_api_fnc_getCurrentRadioList);
};

/*
tre_api_fnc_getCurrentRadioList
parameters: none
return: array of radioIds
*/
_test = [] call EFUNC(api,getCurrentRadioList);
if (ASSERT_TYPE(_test,[])) then {
    PASS(tre_api_fnc_getCurrentRadioList);
} else {
    FAIL(tre_api_fnc_getCurrentRadioList);
};

/*
tre_api_fnc_setPresetData
parameters: radio class string, preset name string, preset data hash
return: success boolean, a copy of the data is stored
*/
_test = ["ACRE_PRC343", "default"] call EFUNC(api,getPresetData);
private _isSet = ["ACRE_PRC343", "tre_api_test", _test] call EFUNC(api,setPresetData);
private _isRejected = !(["ACRE_PRC343", "tre_api_test", locationNull] call EFUNC(api,setPresetData));
private _storedPreset = ["ACRE_PRC343", "tre_api_test"] call EFUNC(api,getPresetData);
if (_isSet && {_isRejected} && {IS_HASH(_storedPreset)} && {_storedPreset isNotEqualTo _test}
    && {count HASH_GET(_storedPreset,"channels") == count HASH_GET(_test,"channels")}) then {
    PASS(tre_api_fnc_setPresetData);
} else {
    FAIL(tre_api_fnc_setPresetData);
};
