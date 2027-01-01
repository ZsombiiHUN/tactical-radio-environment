// Extensions that TRE calls with callExtension, same names as in the calls (without _x64)
// https://community.bistudio.com/wiki/Extensions#Extension_Signatures
class CfgExtensions {
    class ADDON {
        extensions[] = {"tre", "tre_arma", "tre_steam", "tre_dynload"};
        onCheckLoad = "true"; // Always allow loading. Without this entry Arma 3 2.22 shows a "No entry" warning for every extension
    };
};
