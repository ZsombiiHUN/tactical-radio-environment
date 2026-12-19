## Changes

- The AN/PRC-163 now has HOME, FREQ and GPS/TIME pages. Use 7 OPT for audio, power, display and keypad settings, 8 PGM to edit presets, and ENT to jump to a preset in FP. The display no longer takes mouse clicks.
- The AN/PRC-163 display looks like a real LCD: grey glass with uneven backlight, dark grey pixels with a faint shadow, a fine pixel grid, hatched tabs and transmit/receive arrows. It uses a sharp monospaced font (Terminus) with thin large text, in fixed columns like the real radio.
- AN/PRC-163 5 ZERO erases the keys: secure (CT) presets go silent until a key is entered again in 8 PGM, and ZERO stays through power off. Backlight, local/UTC time, keypad lock and ZERO are stored in the radio and stay with it when it changes hands.

- **One voice level control:** Ctrl+Tab and Tab + scroll now share five named levels (whisper, quiet, normal, loud, shout) and one new on-screen display with a voice icon, level bars and the level name. Ctrl+Tab steps through all five and shows the display for a moment. The display has a new place in the layout editor, so a moved volume bar from an older version starts at its default position again.

## Fixes

- **AI hearing players talk is now realistic** (it came over unchanged from ACRE2). A normal voice now carries about 15-30 m instead of about 90 m, a yell about 100-170 m, a whisper a couple of metres. Hills, walls, closed vehicle cabins, wind, rain, running engines and nearby gunfire and explosions now make voices harder to hear. A faint voice only tells the AI roughly where it came from. The **AI Voice Detection** setting now works in decibels (2 = voices count as 6 dB louder, 0.5 = 6 dB quieter, 0 = off).
- Ctrl+Tab no longer jumps from one step below normal straight to shout, or from one step above normal to whisper.
- Scrolling past the loudest or quietest step no longer stores an out-of-range level, which had stopped your voice from being lowered while transmitting on a radio.
- Ctrl+Tab no longer changes your voice level while dead, spectating or in a dialog.
- Changing your voice level during a radio transmission keeps your direct voice one step lower until you release the radio key.
