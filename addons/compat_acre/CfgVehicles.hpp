// Eden modules under their ACRE2 class names. Hidden in the editor, but missions saved with ACRE2 still load them;
// module arguments are saved as <module class>_<argument>, so the old class name also keeps their values.
class CfgVehicles {
    class tre_api_basicMissionSetup;
    class acre_api_basicMissionSetup: tre_api_basicMissionSetup {
        scope = 1;
        scopeCurator = 0;
    };
    class tre_api_DifficultySettings;
    class acre_api_DifficultySettings: tre_api_DifficultySettings {
        scope = 1;
        scopeCurator = 0;
    };
    class tre_api_nameChannels;
    class acre_api_nameChannels: tre_api_nameChannels {
        scope = 1;
        scopeCurator = 0;
    };
};
