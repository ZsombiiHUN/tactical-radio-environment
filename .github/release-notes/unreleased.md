## Fixes

- **Key-up sound no longer repeats when the signal fades (#77):** a weak signal that dropped in and out during one transmission played the key-up sound (and a click) on every dropout, so it sounded like the other player was re-keying again and again. The squelch now has hysteresis (closes 3 dB under its opening level) and a 0.5 s hold, so short dips no longer cut the audio. The key-up sound plays once per transmission, and the end sound only when the transmission really ends. All radios.
- **Missing key-up after overlapping transmissions:** when two transmissions overlapped, the next transmission could start without its key-up sound, and the end sound was skipped while an unheard transmission continued.
- **PRC-343 and PRC-77 with interference off:** they never played the receive start and end sounds.
