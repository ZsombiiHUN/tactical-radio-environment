// TRE's models are released unbinarized, so the game looks up their model config in the main config when it loads them.
// It skips this while no loaded mod has a CfgModels there. Once one does (Yulakia, for example), every model without a
// class of its own uses "Default", and shows config errors when that class is missing or empty.
class CfgModels {
    class Default {
        sections[] = {};
        sectionsInherit = "";
        skeletonName = "";
    };
};
