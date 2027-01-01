#include "script_component.hpp"
/*
 * Author: TRE
 * Radio background: while the player transmits on a radio, the TeamSpeak plugin sends the sound of their game with
 * their voice (listeners' radios play it, players next to them do not hear it twice). This tells the plugin, every
 * RADIO_BACKGROUND_INTERVAL s, whether that is allowed and wanted right now, and how loud.
 *
 * The plugin captures everything the game plays, so the "gate" closes while sounds that are not part of the
 * battlefield would go out: the map, dialogs and menus (UI clicks), Zeus, spectator, the arsenal, ACE's interaction
 * menu, and music (while its played time moves on: music event handlers miss tracks that started before TRE did, and
 * missions remove them with removeAllMusicEventHandlers). After the map, a dialog, the inventory or the arsenal it
 * stays closed for RADIO_BACKGROUND_INTERFACE_TAIL s more: sound mods play paper and fabric when they close (JSRS up
 * to 0.8 s, Project SFX: Remastered up to 1.1 s).
 * ACE's ear ringing and heartbeat need no pause: their sounds (52 Hz rumble and 8.8 kHz tone, heartbeat below 250 Hz)
 * lie outside the 250-3800 Hz band that is sent. Pausing for them closed the gate for 11 s every 3 s while a player
 * kept shooting, so nothing went out in a firefight.
 * The gain makes up for the player's own effects volume and for earplugs or hearing damage (fadeSound), times the
 * background level setting. The plugin then keeps the sound under the talker's own voice (BackgroundShaper): the
 * level setting goes along for that, and whether the player is on a vehicle intercom headset (noise-cancelling).
 * Why the gate is closed goes to the plugin too (its log says what kept the background out of a transmission), and to
 * the RPT when it changes.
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

// The played time stays where it was when a track ends by itself, so only a change means that music plays
private _musicTime = getMusicPlayedTime;
private _musicPlaying = _musicTime > 0 && {_musicTime != GVAR(musicPlayedTime)};
GVAR(musicPlayedTime) = _musicTime;

// Why the gate is closed, "" when open. One word each: the plugin reads it as one parameter (no commas or colons).
private _closed = call {
    if (!_enabled) exitWith {"setting"};
    if (!alive acre_player) exitWith {"dead"};
    if (ACRE_IS_SPECTATOR) exitWith {"spectator"};
    if (visibleMap) exitWith {"map"};
    if (dialog) exitWith {"dialog"};
    if (!isNull curatorCamera || {!isNull (findDisplay ZEUS_INTERFACE_DISPLAY)}) exitWith {"zeus"};
    if (!isNull (findDisplay 49)) exitWith {"pause"};
    if (!isNull (findDisplay 602)) exitWith {"inventory"};
    if (!isNull (findDisplay 1127001) || {!isNull (uiNamespace getVariable ["RscDisplayArsenal", displayNull])}) exitWith {"arsenal"};
    if ((missionNamespace getVariable ["ace_interact_menu_openedMenuType", -1]) >= 0) exitWith {"interaction"};
    if (_musicPlaying && {musicVolume * ((getAudioOptionVolumes select 1) max 0) >= 0.01}) exitWith {"music"};
    ""
};
// The sound of closing them goes on for a moment
if (_closed in ["map", "dialog", "inventory", "arsenal"]) then {
    GVAR(radioBackgroundInterface) = [_closed, diag_tickTime + RADIO_BACKGROUND_INTERFACE_TAIL];
} else {
    if (_closed == "" && {diag_tickTime < (GVAR(radioBackgroundInterface) select 1)}) then {
        _closed = GVAR(radioBackgroundInterface) select 0;
    };
};
private _open = _closed == "";

// The game mixes its sound at (effects volume x fadeSound); undo that, at most RADIO_BACKGROUND_MAX_GAIN
private _played = ((getAudioOptionVolumes select 0) max 0) * (soundVolume max 0);
private _gain = (GVAR(radioBackgroundLevel) / (_played max (1 / RADIO_BACKGROUND_MAX_GAIN))) min RADIO_BACKGROUND_MAX_GAIN;

// On a vehicle intercom headset (pilots, tank crew...): the plugin gives them a noise-cancelling microphone, so steady
// rotor and engine noise stays out of their transmissions. Passengers (cargo seats, even on the passenger intercom)
// and firing from a vehicle (FFV seat) are not on a headset.
private _vehicle = vehicle acre_player;
private _headset = _vehicle != acre_player && {
    private _seat = (fullCrew _vehicle) select {(_x select 0) isEqualTo acre_player};
    _seat isNotEqualTo [] && {((_seat select 0) select 1) != "cargo"} && {!((_seat select 0) param [4, false])} && {
        private _networks = count (_vehicle getVariable [QEGVAR(sys_intercom,intercomNames), []]);
        private _connected = false;
        for "_network" from 0 to _networks - 1 do {
            if ([_vehicle, acre_player, _network] call EFUNC(sys_intercom,isInIntercom)) exitWith { _connected = true; };
        };
        _connected
    }
};

private _state = [_enabled, _open, (round (_gain * 20)) / 20, _closed, GVAR(radioBackgroundLevel), [0, 1] select _headset];
if (_state isNotEqualTo GVAR(radioBackgroundState) || {diag_tickTime >= GVAR(radioBackgroundNextSend)}) then {
    if (_closed isNotEqualTo (GVAR(radioBackgroundState) param [3, ""])) then {
        private _change = if (_open) then {"on"} else {format ["paused: %1", _closed]};
        INFO_1("Radio background %1",_change);
    };
    GVAR(radioBackgroundState) = _state;
    // The plugin closes the gate by itself when it hears nothing for 5 s
    GVAR(radioBackgroundNextSend) = diag_tickTime + 2;
    ["setRadioBackground", _state] call EFUNC(sys_rpc,callRemoteProcedure);
};
