// Radio sorts in the ACE Arsenal (Misc tab and the TRE radio tab). Items that are not radios sort as 0.
class ace_arsenal_sorts {
    class sortBase;
    class GVAR(sortByRange): sortBase {
        scope = 2;
        displayName = CSTRING(sortByRange);
        tabs[] = {{}, {7}};
        statement = SORT_VALUE(STAT_RANGE_OPEN);
    };
    class GVAR(sortByPower): sortBase {
        scope = 2;
        displayName = CSTRING(sortByPower);
        tabs[] = {{}, {7}};
        statement = SORT_VALUE(STAT_POWER);
    };
    class GVAR(sortByFrequency): sortBase {
        scope = 2;
        displayName = CSTRING(sortByFrequency);
        tabs[] = {{}, {7}};
        statement = SORT_VALUE(STAT_FREQUENCY);
    };
};
