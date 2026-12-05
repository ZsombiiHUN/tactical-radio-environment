#include "script_component.hpp"
/*
 * Author: ACRE2Team
 * Creates an TRE hash. This function can also be accessed through the macro HASH_CREATE.
 *
 * Arguments:
 * None
 *
 * Return Value:
 * TRE Hash <HASH>
 *
 * Example:
 * [] call tre_main_fnc_fastHashCreate
 *
 * Public: No
 */

if (ACRE_FAST_HASH_POOL isNotEqualTo []) exitWith {
    private _ret = ACRE_FAST_HASH_POOL deleteAt 0;
    ACRE_FAST_HASH_CREATED_HASHES_NEW pushBack _ret;
    _ret
};

private _ret = HASH_CREATE_NAMESPACE;
ACRE_FAST_HASH_CREATED_HASHES_NEW pushBack _ret;
_ret
