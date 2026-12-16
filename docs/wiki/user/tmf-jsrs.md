# Testing TRE with TMF and JSRS

## TMF radio assignment

Copy [tre_tmf.VR](../../../extras/examples/tre_tmf.VR) into MPMissions. Load CBA, TRE and TMF on server and clients. Leave ACRE2 unloaded. No TMF dependency is needed for other TRE missions.

In Eden, enable TMF radio networks and define one West network with two PRC-152 channels named ALPHA and BRAVO. The example stores these settings in the mission attributes. Each group uses a zero-based TMF_Channellist index. The TRE_Test operator role in description.ext requests one ACRE_PRC152. TMF assigns the radio and sets the channel. The mission only reads the results.

1. Host the mission and join Alpha and Bravo. Check the client RPT for TRE_TMF allocation PASS with channel 1 or 2 respectively.
2. Repeat on a dedicated server. Compare TRE_TMF presets lines across clients and server during that session. Frequencies are randomized at mission start.
3. Join the other group after play begins. Check for JIP=true, the correct channel and the same two frequencies. Confirm one radio in inventory and check the display labels.

## Recorded checks

Arma 3 2.22.154089, CBA 3.20.0, local TRE build and TMF 86dca76. The TMF source build used a numeric major.minor version value for HEMTT. TRE supplies the ACRE spectator control aliases that TMF inherits.

| Dedicated server | ALPHA MHz | BRAVO MHz | Preset checks |
|---|---:|---:|---|
| Vanilla sound | 60.2125 | 61.2125 | Passed |
| JSRS SOUNDMOD 2025 v4.3.0.5 | 60.0312 | 61.0312 | Passed |

Both runs reached post-init with distinct frequencies, matching TX/RX and the expected labels. A startup warning about a3_characters_f was also present on earlier unrelated server runs.

The local client stalled after loading character animations, before it joined the server. Loading only TMF main, common, spectator, assigngear and acre2 removed a missing CBA script warning from the TMF admin menu, but the client still stalled. Hosted play, client radio assignment and join-in-progress remain unverified.

## JSRS listening test still required

The dedicated server runs without sound. Its startup result cannot establish clipping, duplicate audio or the balance between voices and game audio. No JSRS-specific patch or tuning is justified by this result.

Use the same scene and microphone recording for both runs. Keep Arma and TeamSpeak volumes fixed. Start with Enhanced Audio and 3D Headphone Audio enabled, effect sliders at 100%, sidetone off, battlefield audio at 0.5 and TeamSpeak Opus Voice quality 5 or higher. Compare vanilla and JSRS on stable Arma. Record any profiling-branch run separately.

- With battlefield audio off, compare direct speech, reverb, HRTF and radio speech. These effects run in the TeamSpeak plugin.
- Turn battlefield audio on and repeat outdoors, indoors and inside a vehicle with engines, rotor noise, explosions and gunfire. Compare a nearby listener and a distant one. Repeat with two talkers.
- Save the received recordings and [plugin logs](radio-background.md). Check for repeated transients, extra spatial processing, clipped peaks and differences in background level relative to speech. Record the scene, distance and settings with each observation.
