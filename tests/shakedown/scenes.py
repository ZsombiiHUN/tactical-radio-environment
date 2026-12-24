"""What run_manpack.py checks in the running games, one function per scene. Each leaves the games as it found them:
both players on foot, alive, 2 m apart, with their radios on channel 1."""
import subprocess
import time

from test_manpack import check

SCENES = {}
RADIOS = ("PRC152", "PRC343", "PRC148", "PRC163", "PRC117F", "PRC77", "SEM52SL", "SEM70", "BF888S")
BOTH = ("p1", "p2")


def scene(function):
    SCENES[function.__name__.replace("_", "-")] = function
    return function


# ---------------------------------------------------------------- helpers

def place(t, machine, east, north=4000):
    t.game.run(machine, "player setPosASL [4000 + (_this select 0), _this select 1, 5]; player setDir (_this select 2); 1",
               east, north, 90 if machine == "p1" else 270)
    time.sleep(.7)


def give_radios(t):
    """One of each kind for both players, in a backpack that would be too heavy to fill by hand."""
    for machine in BOTH:
        t.game.run(machine, "removeBackpack player; player addBackpack 'B_Carryall_mcamo'; "
                            "{(backpackContainer player) addItemCargoGlobal ['ACRE_' + _x, 1]} forEach _this; 1",
                   *(kind for kind in RADIOS if kind != "PRC343"))  # every soldier starts with a PRC-343
    ids = {}
    for machine in BOTH:
        ready = t.game.wait(machine, "count ([] call tre_api_fnc_getCurrentRadioList) >= " + str(len(RADIOS)), 40)
        found = t.game.run(machine, "[] call tre_api_fnc_getCurrentRadioList")
        ids[machine] = {kind: next((r for r in found if r.lower().startswith(f"acre_{kind.lower()}_id_")), None) for kind in RADIOS}
        assert ready and all(ids[machine].values()), (machine, found)
    return ids


def event(t, machine, radio, name, value):
    t.game.run(machine, "![_this select 0, _this select 1, _this select 2] call tre_sys_data_fnc_dataEvent; 1", radio, name, value)


def use(t, kind, other=None):
    """Both take this radio; all their others are off, so that nothing else can receive it."""
    for machine, own in zip(BOTH, (kind, other or kind)):
        t.game.run(machine, "!params ['_use', '_all']; "
                            "{[_x, 'setOnOffState', [0, 1] select (_x == _use)] call tre_sys_data_fnc_dataEvent} forEach _all; "
                            "[_use] call tre_api_fnc_setCurrentRadio; 1", t.ids[machine][own], list(t.ids[machine].values()))
    time.sleep(.3)


# ---------------------------------------------------------------- scenes

@scene
def direct(t):
    """Direct speech: distance, both ways, a wall in between, and voice activation."""
    place(t, "p1", 0)
    place(t, "p2", 2)
    near = t.heard("direct speech at 2 m", "p1", "p2", "key")
    t.heard("direct speech the other way", "p2", "p1", "key")
    place(t, "p2", 25)
    far = t.heard("direct speech at 25 m", "p1", "p2", "key", -80)
    check("direct speech gets quieter with distance", far < near-6, f"{near:.0f} dBFS at 2 m, {far:.0f} dBFS at 25 m")
    place(t, "p2", 900)
    t.silent("direct speech at 900 m", "p1", "p2", "key")
    t.talk_key("p1", "key", True)
    time.sleep(.5)
    place(t, "p2", 2)
    t.heard("a player who comes closer while the other already talks", "p1", "p2", "key held")
    t.voices["p1"].run("mode voice")
    t.heard("direct speech with voice activation", "p1", "p2", "nothing")
    t.voices["p1"].run("mode ptt")


@scene
def radio(t):
    """The two radios most players have: range, both ways, channels."""
    use(t, "PRC343")
    place(t, "p2", 900)
    t.silent("squad radio (PRC-343) at 900 m", "p1", "p2", "radio")
    place(t, "p2", 100)
    t.heard("squad radio (PRC-343) at 100 m", "p1", "p2", "radio")
    place(t, "p2", 900)
    use(t, "PRC152")
    t.heard("radio at 900 m", "p1", "p2", "radio")
    t.heard("radio the other way", "p2", "p1", "radio")
    free = all([t.game.wait(m, "ACRE_BROADCASTING_RADIOID == ''", 5) for m in BOTH])
    check("both radios are free again", free)
    check("microphones closed afterwards", not any(v.state()["sending"] for v in t.voices.values()))
    t.game.run("p2", "![1] call tre_sys_core_fnc_switchChannelFast")
    time.sleep(1)  # the click of the switch
    t.silent("radio on another channel", "p1", "p2", "radio")
    t.game.run("p1", "![1] call tre_sys_core_fnc_switchChannelFast")
    t.heard("both on the other channel", "p1", "p2", "radio")
    for machine in BOTH:
        t.game.run(machine, "![-1] call tre_sys_core_fnc_switchChannelFast")
    place(t, "p2", 2)


@scene
def models(t):
    """Every other kind of radio, with all others switched off."""
    place(t, "p2", 100)
    for kind in RADIOS[2:]:
        use(t, kind)
        t.heard(f"{kind} at 100 m", "p1", "p2", "radio")
    place(t, "p2", 2)


@scene
def controls(t):
    """What players set on a radio: ear, volume, headset, loudspeaker, off, and a key per radio."""
    game, own = t.game, t.ids["p2"]["PRC152"]
    use(t, "PRC152")
    place(t, "p2", 100)
    normal = t.heard("radio in both ears", "p1", "p2", "radio")
    for ear, name, quiet in ((-1, "left", 1), (1, "right", 0)):
        game.run("p2", "![_this select 0] call tre_sys_core_fnc_switchRadioEar", ear)
        samples = t.record(f"radio in the {name} ear", "p1", "p2", "radio")
        levels = [t.loudest(samples[side::2]) for side in (0, 1)]
        check(f"radio in the {name} ear only", levels[quiet] < -60 and levels[1-quiet] > -40, f"left {levels[0]:.0f}, right {levels[1]:.0f} dBFS")
    game.run("p2", "![0] call tre_sys_core_fnc_switchRadioEar")
    before = game.run("p2", "![_this select 0] call tre_api_fnc_getRadioVolume", own)
    game.run("p2", "![_this select 0, 0.2] call tre_api_fnc_setRadioVolume", own)
    low = t.heard("radio turned down", "p1", "p2", "radio", -75)
    game.run("p2", "![_this select 0, _this select 1] call tre_api_fnc_setRadioVolume", own, before)
    check("turning it down makes it quieter", low < normal-3, f"{normal:.0f} and {low:.0f} dBFS")
    game.run("p2", "![] call tre_sys_core_fnc_toggleHeadset")
    lowered = t.heard("headset lowered", "p1", "p2", "radio", -75)
    game.run("p2", "![] call tre_sys_core_fnc_toggleHeadset")
    check("a lowered headset is quieter", lowered < normal-3, f"{normal:.0f} and {lowered:.0f} dBFS")
    check("the radio has a loudspeaker", game.run("p2", "![_this select 0, true] call tre_api_fnc_setRadioSpeaker", own))
    t.heard("radio on its loudspeaker", "p1", "p2", "radio")
    game.run("p2", "![_this select 0, false] call tre_api_fnc_setRadioSpeaker", own)
    event(t, "p2", own, "setOnOffState", 0)
    t.silent("radio switched off", "p1", "p2", "radio")
    event(t, "p2", own, "setOnOffState", 1)
    # A key for each radio: the second one transmits on the PRC-343 while the PRC-152 is the active radio
    for machine in BOTH:
        event(t, machine, t.ids[machine]["PRC343"], "setOnOffState", 1)
    order = [t.ids["p1"]["PRC152"], t.ids["p1"]["PRC343"]]
    check("radio keys assigned", game.run("p1", "![_this] call tre_api_fnc_setMultiPushToTalkAssignment", *order))
    event(t, "p2", own, "setOnOffState", 0)
    t.silent("the first radio's key, with only the other radio on", "p1", "p2", "radio 1")
    t.heard("the second radio's key", "p1", "p2", "radio 2")
    use(t, "PRC152")
    place(t, "p2", 2)


@scene
def jamming(t):
    """A jammer next to the listener drowns the PRC-152, not the PRC-343 on its other band, and can be switched off."""
    use(t, "PRC152")
    place(t, "p2", 100)
    jammer = t.game.run("server", "zz_jammer = createVehicle ['Land_PortableGenerator_01_F', [4110, 4000, 0], [], 0, 'CAN_COLLIDE']; "
                                  "[zz_jammer, 5000, [30, 512], []] call tre_api_fnc_addJammer")
    check("jammer added", bool(jammer))
    time.sleep(1.5)
    score, level, _ = t.compare(t.record("radio next to a jammer", "p1", "p2", "radio"))
    check("a jammer drowns the radio", score < .5, f"likeness {score:.2f}, {level:.0f} dBFS")
    use(t, "PRC343")
    t.heard("a radio outside the jammer's band", "p1", "p2", "radio")
    use(t, "PRC152")
    t.game.run("server", "[_this select 0, false] call tre_api_fnc_setJammerState", jammer)
    time.sleep(1.5)
    t.heard("jammer switched off", "p1", "p2", "radio")
    t.game.run("server", "[_this select 0] call tre_api_fnc_removeJammer; deleteVehicle zz_jammer; 1", jammer)
    place(t, "p2", 2)


@scene
def languages(t):
    """Babel: a language that the listener does not speak is not understood."""
    for machine in BOTH:
        t.game.run(machine, "!zz_spoken = ACRE_SPOKEN_LANGUAGES; ['en', 'English'] call tre_api_fnc_babelAddLanguageType; "
                            "['gr', 'Greek'] call tre_api_fnc_babelAddLanguageType; ['en'] call tre_api_fnc_babelSetSpokenLanguages; 1")
    plain = t.record("the same language", "p1", "p2", "key")
    check("the same language: heard", t.compare(plain)[0] > .6, f"likeness {t.compare(plain)[0]:.2f}")
    t.game.run("p1", "!['en', 'gr'] call tre_api_fnc_babelSetSpokenLanguages; ['gr'] call tre_api_fnc_babelSetSpeakingLanguage; 1")
    time.sleep(.5)
    foreign = t.record("a foreign language", "p1", "p2", "key")
    check("a foreign language: something is heard", t.loudest(foreign) > -50, f"{t.loudest(foreign):.0f} dBFS")
    check("a foreign language: not understood", t.tone(foreign) < t.tone(plain)-.2,
          f"voice pitch {t.tone(plain):.2f} in the same language, {t.tone(foreign):.2f} in the foreign one")
    for machine in BOTH:
        t.game.run(machine, "!tre_sys_core_languages = []; ACRE_SPOKEN_LANGUAGES = zz_spoken; ACRE_CURRENT_LANGUAGE_ID = 0; 1")


@scene
def god_mode(t):
    """An admin's voice reaches the chosen players anywhere, and nobody else."""
    way = ("[1] call tre_sys_godmode_fnc_handlePttKeyPress", "[1] call tre_sys_godmode_fnc_handlePttKeyPressUp")
    place(t, "p2", 900)
    t.game.run("p1", "![true, true] call tre_api_fnc_godModeConfigureAccess; "
                     "[allPlayers select {name _x == 'p2'}, 0] call tre_api_fnc_godModeModifyGroup; 1")
    t.heard("god mode at 900 m", "p1", "p2", way)
    t.game.run("p1", "![[player], 0] call tre_api_fnc_godModeModifyGroup; 1")
    t.silent("god mode to somebody else", "p1", "p2", way)
    t.game.run("p1", "![[], 0] call tre_api_fnc_godModeModifyGroup; [false, false] call tre_api_fnc_godModeConfigureAccess; 1")
    place(t, "p2", 2)


@scene
def spectator(t):
    """Spectators hear each other and the living, who do not hear them."""
    game = t.game

    def spectate(machine, on):
        game.run(machine, "![_this select 0] call tre_api_fnc_setSpectator", on)
        ident = t.voices[machine].state()["id"]
        condition = f"{ident} in ACRE_SPECTATORS_LIST"
        for other in BOTH:
            assert game.wait(other, condition if on else f"!({condition})", 5), f"{other} does not know that {machine} spectates: {on}"

    spectate("p2", True)
    t.heard("a spectator hears a living player", "p1", "p2", "key")
    t.silent("a living player does not hear a spectator", "p2", "p1", "key")
    use_all = "[_this select 0, 'setOnOffState', 1] call tre_sys_data_fnc_dataEvent; [player, _this select 0] call tre_api_fnc_addSpectatorRadio"
    use(t, "PRC152")
    place(t, "p2", 900)
    check("a spectator gets a radio", game.run("p2", "!"+use_all, t.ids["p2"]["PRC152"]))
    t.heard("a spectator listens to a radio", "p1", "p2", "radio")
    game.run("p2", "![player] call tre_api_fnc_removeAllSpectatorRadios; ACRE_SPECTATOR_RADIOS = []; 1")
    spectate("p1", True)
    t.heard("two spectators 900 m apart", "p1", "p2", "key")
    game.run("p2", "![] call tre_sys_core_fnc_toggleHeadset")
    t.silent("spectators muted", "p1", "p2", "key")
    game.run("p2", "![] call tre_sys_core_fnc_toggleHeadset")
    spectate("p1", False)
    spectate("p2", False)
    place(t, "p2", 2)
    t.heard("alive again", "p2", "p1", "key")


@scene
def vehicle(t):
    """The intercom, the infantry phone, a closed cabin, and the vehicle's own radio."""
    game = t.game
    intercom = ("[0] call tre_sys_intercom_fnc_handlePttKeyPress", "[0] call tre_sys_intercom_fnc_handlePttKeyPressUp")
    place(t, "p2", 10)
    outside = t.heard("10 m apart, no vehicle", "p1", "p2", "key", -80)
    game.run("server", "zz_apc = createVehicle ['B_APC_Wheeled_01_cannon_F', [4000, 4006, 0], [], 0, 'CAN_COLLIDE']; publicVariable 'zz_apc'; 1")
    for machine in BOTH:
        assert game.wait(machine, "!isNil 'zz_apc' && {!isNull zz_apc}", 10), "no vehicle"
    game.run("p1", "player moveInDriver zz_apc; 1")
    check("the vehicle gets its radio", game.wait("p1", "vehicle player == zz_apc && {[zz_apc] call tre_api_fnc_areVehicleRacksInitialized}", 20))
    game.run("server", "zz_second = createVehicle ['B_APC_Wheeled_01_cannon_F', [4000, 4100, 0], [], 0, 'CAN_COLLIDE']; publicVariable 'zz_second'; 1")
    phones = "[zz_apc, zz_second] apply {_x getVariable ['tre_sys_intercom_infantryPhoneInfo', []]}"
    game.wait("p2", "!isNil 'zz_second' && {!isNull zz_second}", 10)
    time.sleep(1)
    first, second = game.run("p2", phones)
    check("a second vehicle of the same type has its phone in the same place", first and first == second, f"{first} and {second}")
    game.run("server", "deleteVehicle zz_second; 1")
    cabin = t.heard("from inside a closed vehicle", "p1", "p2", "key", -80)
    check("the cabin muffles the voice", cabin < outside-6, f"{outside:.0f} dBFS outside, {cabin:.0f} dBFS from inside")

    # Station: crew intercom, receive and transmit, only while the intercom key is held
    station = ("!private _set = {[zz_apc, player, 0, _this select 0, _this select 1] call tre_sys_intercom_fnc_setStationConfiguration}; "
               "['connection', _this select 0] call _set; ['voiceActivation', _this select 1] call _set; 1")
    game.run("p1", station, 3, False)
    phone = "![zz_apc, player, _this select 0, 0] call tre_sys_intercom_fnc_updateInfantryPhoneStatus; 1"
    place(t, "p2", -1, 4000)  # the phone hangs on the back of the vehicle and reaches 3 m
    game.run("p2", phone, 1)
    time.sleep(1.5)
    beside = t.heard("infantry phone, driver not on the intercom key", "p1", "p2", "key", -80)
    on_phone = t.heard("infantry phone, driver on the intercom key", "p1", "p2", intercom, -30)
    check("the infantry phone is louder than the cabin wall", on_phone > beside+6, f"{on_phone:.0f} and {beside:.0f} dBFS")
    game.run("p1", station, 3, True)
    time.sleep(1.5)
    t.heard("the driver hears the infantry phone", "p2", "p1", "key", -30)
    check("the infantry phone is still picked up", game.run("p2", "!((zz_apc getVariable ['tre_sys_intercom_unitInfantryPhone', [objNull]]) select 0) isEqualTo player"))
    game.run("p2", phone, 0)

    game.run("p2", "player moveInGunner zz_apc; 1")
    check("both in the vehicle", game.wait("p2", "gunner zz_apc == player", 10))
    time.sleep(1)
    game.run("p2", station, 3, True)
    time.sleep(1.5)
    t.heard("intercom from the driver to the gunner", "p1", "p2", "key", -30)
    t.heard("intercom from the gunner to the driver", "p2", "p1", "key", -30)

    # The vehicle's PRC-117F, against the one in the other player's backpack
    game.run("p2", "moveOut player; 1")
    game.wait("p2", "isNull objectParent player", 10)
    place(t, "p2", 900)
    use(t, "PRC117F")
    event(t, "p1", t.ids["p1"]["PRC117F"], "setOnOffState", 0)
    rack = game.run("p1", "!private _radio = [([zz_apc] call tre_api_fnc_getVehicleRacks) select 0] call tre_api_fnc_getMountedRackRadio; "
                          "[1, true] call tre_sys_intercom_fnc_switchWorkKnobFast; _radio")
    check("the vehicle's radio", rack and rack not in t.ids["p1"].values(), str(rack))
    event(t, "p1", rack, "setOnOffState", 1)
    time.sleep(1.5)
    t.heard("the vehicle's radio at 900 m", "p1", "p2", "radio")
    t.heard("and back to the vehicle's radio", "p2", "p1", "radio")
    game.run("p1", "![-1, true] call tre_sys_intercom_fnc_switchWorkKnobFast; moveOut player; 1")
    game.wait("p1", "isNull objectParent player", 10)
    game.run("server", "deleteVehicle zz_apc; 1")
    place(t, "p1", 0)
    place(t, "p2", 2)
    use(t, "PRC152")


@scene
def zeus(t):
    """Zeus talks and hears from the camera."""
    game = t.game
    way = ("[] call tre_sys_zeus_fnc_handleZeusSpeakPress", "[] call tre_sys_zeus_fnc_handleZeusSpeakPressUp")
    place(t, "p2", 900)
    game.run("server", "zz_curator = (createGroup [sideLogic, true]) createUnit ['ModuleCurator_F', [0, 0, 0], [], 0, 'NONE']; "
                       "((allPlayers select {name _x == 'p1'}) select 0) assignCurator zz_curator; 1")
    game.wait("p1", "!isNull (getAssignedCuratorLogic player)", 10)
    camera = game.run("p1", "zz_camera = tre_sys_zeus_zeusCommunicateViaCamera; tre_sys_zeus_zeusCommunicateViaCamera = true; openCuratorInterface; zz_camera")
    check("Zeus opens", game.wait("p1", "!isNull (findDisplay 312) && {!isNull curatorCamera}", 15))
    game.run("p1", "curatorCamera setPosASL [4905, 4000, 12]; 1")
    time.sleep(1)
    t.heard("Zeus talks from the camera, 900 m from their body", "p1", "p2", way)
    t.heard("Zeus hears a player at the camera", "p2", "p1", "key")
    game.run("p1", "curatorCamera setPosASL [4400, 4600, 12]; 1")
    time.sleep(1)
    t.silent("Zeus's camera far away: the player does not hear them", "p1", "p2", way)
    t.silent("Zeus's camera far away: Zeus does not hear the player", "p2", "p1", "key")
    game.run("p1", "(findDisplay 312) closeDisplay 2; tre_sys_zeus_zeusCommunicateViaCamera = _this select 0; 1", camera)
    game.wait("p1", "isNull (findDisplay 312)", 10)
    game.run("server", "unassignCurator zz_curator; deleteVehicle zz_curator; 1")
    place(t, "p2", 2)
    t.heard("Zeus closed: direct speech", "p1", "p2", "key")


@scene
def unconscious(t):
    """An unconscious player cannot speak, neither directly nor on the radio, and can again afterwards."""
    use(t, "PRC152")
    t.game.run("p1", "player setUnconscious true; 1")
    check("unconscious: the game closes the microphone",
          t.game.wait("p1", "[player] call tre_sys_core_fnc_isMuted") and not t.voices["p1"].state()["sending"])
    time.sleep(1)
    t.silent("unconscious: direct speech", "p1", "p2", "key")
    t.silent("unconscious: radio", "p1", "p2", "radio")
    t.game.run("p1", "player setUnconscious false; 1")
    t.game.wait("p1", "!([player] call tre_sys_core_fnc_isMuted)")
    time.sleep(1)
    t.heard("awake again: direct speech", "p1", "p2", "key")


@scene
def crowd(t):
    """Twenty people without TRE talk in the same channel all the time: players do not hear them, only each other."""
    use(t, "PRC152")
    place(t, "p2", 900)
    speech = t.voices["p1"].work/"mic.wav"
    with t.crowd(20) as people:
        for person in people:
            person.stdin.write("mode ptt\n" + "join 2\n" + "".join(f"play {speech}\n" for _ in range(60)))
            person.stdin.flush()
        voice = t.voices["p2"]
        talking = [0]

        def all_there():
            seen = [line.split()[2:4] for line in voice.run("people") if line.startswith("person ")]
            talking[0] = max(talking[0], sum(channel == "2" and speaks == "1" for channel, speaks in seen))
            return sum(channel == "2" for channel, _ in seen) == 22 and talking[0] >= 10
        check("twenty more people talk in the channel", voice.wait(all_there, 20), f"{talking[0]} talking at once")
        voice.run("record")
        time.sleep(2)
        voice.run(f"stop {t.out/'people without TRE.wav'}")
        level = t.loudest(t.read_wav(t.out/"people without TRE.wav"))
        check("people without TRE are not heard in the game", level < -60, f"{level:.0f} dBFS")
        t.heard("radio with all of them talking", "p1", "p2", "radio")
        t.heard("radio the other way with all of them talking", "p2", "p1", "radio")
    place(t, "p2", 2)


@scene
def voice_server_restart(t):
    """The voice server goes away while somebody transmits. Last, because everybody gets a new ID."""
    use(t, "PRC152")
    place(t, "p2", 900)
    marks = {machine: len(voice.lines) for machine, voice in t.voices.items()}
    t.talk_key("p2", "radio", True)
    t.game.wait("p2", "ACRE_BROADCASTING_RADIOID != ''")
    t.restart_server()
    back = all(v.wait(lambda v=v, m=m: v.logged("TRE is ready", marks[m]), 40) for m, v in t.voices.items())
    again = all([v.wait(lambda v=v: v.state()["in_game"] == 1, 40) for v in t.voices.values()])
    check("the voice server restarts in the middle of the game: both are back", back and again)
    known = all([t.game.wait(m, f"tre_sys_core_ts3id == {v.state()['id']}", 15) for m, v in t.voices.items()])
    check("and the games know their new IDs", known)
    for voice in t.voices.values():
        voice.wait(lambda v=voice: v.state()["channel"] == 2, 15)
    time.sleep(3)
    t.talk_key("p2", "radio", False)
    time.sleep(1)
    t.heard("radio after a restart that cut the listener's own transmission", "p1", "p2", "radio")
    t.heard("radio after the restart the other way", "p2", "p1", "radio")
    place(t, "p2", 2)
