class Cfg3DEN {
    class Object {
        class AttributeCategories {
            class acre_attributes {
                class Attributes {
                    class GVAR(edenSetup) {
                        // Key under which Eden saves the value in mission.sqm; kept from ACRE2 so existing missions keep their setup
                        property = "acre_sys_radio_edenSetup";
                        condition = "objectBrain";
                        control = "Edit";
                        typeName = "STRING";
                        displayName = CSTRING(3den_RadioSetup_DisplayName);
                        tooltip = CSTRING(3den_RadioSetup_Description);
                        defaultValue = "[[""ACRE_PRC343"",[1,1]],[""ACRE_PRC152"",1],[""ACRE_PRC117F"",1]]";
                        expression = QUOTE(_this setVariable [ARR_3(QQGVAR(setup),_value,true)]);
                    };
                };
            };
        };
    };
};
