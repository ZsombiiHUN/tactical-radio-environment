// Package the adjacent tre_beacon.VR folder inside this test-only PBO.
class CfgPatches {
    class tre_beacon_demo {
        name = "TRE Beacon Hunt";
        requiredAddons[] = {"tre_sys_beacon"};
        requiredVersion = 2.14;
        units[] = {};
        weapons[] = {};
    };
};

class CfgMissions {
    class Missions {
        class TRE_BeaconHunt {
            briefingName = "TRE - Beacon Hunt";
            directory = "z\tre\addons\beacon_demo\tre_beacon.VR";
        };
    };
};
