// @check EXT-01 TRE's extensions are listed in CfgExtensions and still answer
// @tags extensions

["p1", {
    private _listed = [];
    {
        _listed append ((getArray (_x >> "extensions")) apply {toLower _x});
    } forEach ("true" configClasses (configFile >> "CfgExtensions"));
    ["tre", "tre_arma", "tre_steam", "tre_dynload"] - _listed
}, "==", [], "extensions missing from CfgExtensions"] call skd_fnc_expectOn;

// Arma 3 2.22 shows a "No entry" warning for every extension when this is missing
["p1", { getText (configFile >> "CfgExtensions" >> "tre_main" >> "onCheckLoad") }, "!=", "", "onCheckLoad is set"] call skd_fnc_expectOn;

["p1", { "tre" callExtension "version" }, "!=", "", "tre answers"] call skd_fnc_expectOn;
["p1", { ("tre_arma" callExtension ["reset", []]) select 2 }, "==", 0, "tre_arma is loaded and called"] call skd_fnc_expectOn;
