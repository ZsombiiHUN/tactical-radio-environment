#include "script_component.hpp"

#include "XEH_PREP.hpp"

if (!hasInterface) exitWith {};

#ifdef USE_DEBUG_EXTENSIONS
// Load extension before first use
"tre_dynload" callExtension format["load:%1", "z\tre\tre_x64.dll"];
private _list = "tre_dynload" callExtension "list";
INFO_1("USE_DEBUG_EXTENSIONS enabled %1",_list);;
#endif

private _initStart = diag_tickTime;
["init", []] call FUNC(callExt);
INFO_1("Extension init took %1 ms",round ((diag_tickTime - _initStart) * 1000));
