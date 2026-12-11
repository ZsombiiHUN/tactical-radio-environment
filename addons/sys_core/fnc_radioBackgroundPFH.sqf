#include "script_component.hpp"
/*
 * Author: TRE
 * Radio background: while the player transmits on a radio, the TeamSpeak plugin sends the sound of their game with
 * their voice (listeners' radios play it, players next to them do not hear it twice). This tells the plugin, every
 * RADIO_BACKGROUND_INTERVAL s, whether that is allowed and wanted right now, and how loud.
 *
 * The plugin captures everything the game plays, so the "gate" closes while sounds that are not part of the
 * battlefield would go out: the map, dialogs and menus (UI clicks), Zeus, spectator, the arsenal, ACE's interaction
 * menu, ACE's ear ringing and heartbeat, and music.
 * The gain makes up for the player's own effects volume and for earplugs or hearing damage (fadeSound), so every
 * player's background goes out about as loud, times the background level setting.
 *
 * Arguments:
 * 0: PFH arguments (unused) <ARRAY>
 * 1: PFH handle (unused) <NUMBER>
 *
 * Return Value:
 * None
 *
 * Example:
 * [FUNC(radioBackgroundPFH), RADIO_BACKGROUND_INTERVAL, []] call CBA_fnc_addPerFrameHandler
 *
 * Public: No
 */

private _enabled = GVAR(radioBackground);

private _open = _enabled && {alive acre_player} && {!ACRE_IS_SPECTATOR} && {!visibleMap} && {!dialog} && {isNull curatorCamera} && {
    // Pause menu, inventory, Zeus interface, ACE arsenal, vanilla arsenal
    isNull (findDisplay 49) && {isNull (findDisplay 602)} && {isNull (findDisplay ZEUS_INTERFACE_DISPLAY)} && {isNull (findDisplay 1127001)}
    && {isNull (uiNamespace getVariable ["RscDisplayArsenal", displayNull])}
} && {
    (missionNamespace getVariable ["ace_interact_menu_openedMenuType", -1]) < 0
} && {
    // ACE plays its ear ringing (about 11 s) when it sets ace_hearing_time3
    private _ringTime = missionNamespace getVariable ["ace_hearing_time3", 0];
    _ringTime <= 0 || {CBA_missionTime - _ringTime > RADIO_BACKGROUND_EAR_RINGING}
} && {
    !(missionNamespace getVariable ["ace_medical_feedback_heartBeatEffectRunning", false])
} && {
    !GVAR(musicPlaying) || {musicVolume * ((getAudioOptionVolumes select 1) max 0) < 0.01}
};

// The game mixes its sound at (effects volume x fadeSound); undo that, at most RADIO_BACKGROUND_MAX_GAIN
private _played = ((getAudioOptionVolumes select 0) max 0) * (soundVolume max 0);
private _gain = (GVAR(radioBackgroundLevel) / (_played max (1 / RADIO_BACKGROUND_MAX_GAIN))) min RADIO_BACKGROUND_MAX_GAIN;

private _state = [_enabled, _open, (round (_gain * 20)) / 20];
if (_state isNotEqualTo GVAR(radioBackgroundState) || {diag_tickTime >= GVAR(radioBackgroundNextSend)}) then {
    GVAR(radioBackgroundState) = _state;
    // The plugin closes the gate by itself when it hears nothing for 5 s
    GVAR(radioBackgroundNextSend) = diag_tickTime + 2;
    ["setRadioBackground", _state] call EFUNC(sys_rpc,callRemoteProcedure);
};
