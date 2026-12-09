// Radio stats in the ACE Arsenal (Misc tab and the TRE radio tab), from the radios' tre_arsenalStats_* config. Each
// stat is hidden for radios without data for it. The Virtual Arsenal shows the same text as tooltips (fnc_radioTooltip).
class ace_arsenal_stats {
    class statBase;
    class GVAR(frequencyRange): statBase {
        scope = 2;
        priority = 9;
        stats[] = {QEGVAR(arsenalStats,frequencyMin), QEGVAR(arsenalStats,frequencyMax)};
        displayName = CSTRING(frequencyRange);
        showText = 1;
        textStatement = STAT_TEXT(STAT_FREQUENCY);
        condition = STAT_SHOWN(STAT_FREQUENCY);
        tabs[] = {{}, {7}};
    };
    class GVAR(transmitPower): statBase {
        scope = 2;
        priority = 8;
        stats[] = {QEGVAR(arsenalStats,transmitPowerMin), QEGVAR(arsenalStats,transmitPower)};
        displayName = CSTRING(transmitPower);
        showText = 1;
        textStatement = STAT_TEXT(STAT_POWER);
        condition = STAT_SHOWN(STAT_POWER);
        tabs[] = {{}, {7}};
    };
    class GVAR(rackPower): statBase {
        scope = 2;
        priority = 7;
        stats[] = {QEGVAR(arsenalStats,rackPower)};
        displayName = CSTRING(rackPower);
        showText = 1;
        textStatement = STAT_TEXT(STAT_RACK_POWER);
        condition = STAT_SHOWN(STAT_RACK_POWER);
        tabs[] = {{}, {7}};
    };
    class GVAR(rangeOpen): statBase {
        scope = 2;
        priority = 6;
        stats[] = {QEGVAR(arsenalStats,range)};
        displayName = CSTRING(rangeOpen);
        showText = 1;
        textStatement = STAT_TEXT(STAT_RANGE_OPEN);
        condition = STAT_SHOWN(STAT_RANGE_OPEN);
        tabs[] = {{}, {7}};
    };
    class GVAR(rangeTown): statBase {
        scope = 2;
        priority = 5;
        stats[] = {QEGVAR(arsenalStats,range)};
        displayName = CSTRING(rangeTown);
        showText = 1;
        textStatement = STAT_TEXT(STAT_RANGE_TOWN);
        condition = STAT_SHOWN(STAT_RANGE_TOWN);
        tabs[] = {{}, {7}};
    };
    class GVAR(effectiveRange): statBase {
        scope = 2;
        priority = 5;
        stats[] = {QEGVAR(arsenalStats,effectiveRange)};
        displayName = CSTRING(effectiveRange);
        showText = 1;
        textStatement = STAT_TEXT(STAT_RANGE_LEGACY);
        condition = STAT_SHOWN(STAT_RANGE_LEGACY);
        tabs[] = {{}, {7}};
    };
    class GVAR(voice): statBase {
        scope = 2;
        priority = 4;
        stats[] = {QEGVAR(arsenalStats,voice)};
        displayName = CSTRING(voice);
        showText = 1;
        textStatement = STAT_TEXT(STAT_VOICE);
        condition = STAT_SHOWN(STAT_VOICE);
        tabs[] = {{}, {7}};
    };
    class GVAR(compatible): statBase {
        scope = 2;
        priority = 3;
        stats[] = {QEGVAR(arsenalStats,modes), QEGVAR(arsenalStats,frequencyMin), QEGVAR(arsenalStats,frequencyMax)};
        displayName = CSTRING(compatible);
        showText = 1;
        textStatement = STAT_TEXT(STAT_COMPATIBLE);
        condition = STAT_SHOWN(STAT_COMPATIBLE);
        tabs[] = {{}, {7}};
    };
    class GVAR(externalSpeaker): statBase {
        scope = 2;
        priority = 2;
        stats[] = {QEGVAR(arsenalStats,externalSpeaker)};
        displayName = CSTRING(externalSpeaker);
        showText = 1;
        textStatement = STAT_TEXT(STAT_EXTERNAL_SPEAKER);
        condition = STAT_SHOWN(STAT_EXTERNAL_SPEAKER);
        tabs[] = {{}, {7}};
    };
};
