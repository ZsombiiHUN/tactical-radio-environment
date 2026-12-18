---
title: Radio Signal Loss
---

TRE works out the strength of every radio link from published radio propagation methods of the International Telecommunication Union (ITU-R), on the map's real terrain. For performance this runs in the extension, not in SQF. A receiver hears a transmission when the signal is above its squelch; how clean it sounds follows how far the signal is above the receiver's sensitivity (about 30 dB from the noise floor to a fully quiet signal).

### What changes the signal

- **Distance and frequency**: free-space loss.
- **Terrain**: hills, ridges and the curvature of the Earth, with [ITU-R P.452](https://www.itu.int/rec/R-REC-P.452/en)'s "delta-Bullington" diffraction model on the map's height data. Paths over the sea are better than over land at low VHF.
- **Height**: the higher the antenna, the further it reaches. A soldier on a hill, a roof or a tower, or a vehicle or ground spike mast antenna, does much better than one in a valley. Standing, kneeling and prone change the height of a worn radio's antenna.
- **Ground near the antennas**: low antennas lose signal to the ground ([ITU-R P.2108](https://www.itu.int/rec/R-REC-P.2108/en) height gain). On short paths two-ray ground reflection is used instead, so soldiers close together always hear each other.
- **Woodland**: trees between the antennas cost signal ([ITU-R P.833](https://www.itu.int/rec/R-REC-P.833/en)). TRE counts the trees from each antenna towards the other one, for an antenna inside a forest or in the open facing one. Only the part of the path below the treetops counts: talking to a helicopter or across a valley, the path soon rises above the trees. Trees behind you do not count. This hurts the 2.4 GHz AN/PRC-343 a lot and VHF radios only a little, as in real life.
- **Towns**: an antenna below the surrounding buildings loses signal ([ITU-R P.2108](https://www.itu.int/rec/R-REC-P.2108/en)), and towns are noisy for radios ([ITU-R P.372](https://www.itu.int/rec/R-REC-P.372/en)), which matters most on low VHF. Out in empty countryside the radio noise is lowest.
- **Inside buildings**: building entry loss ([ITU-R P.2109](https://www.itu.int/rec/R-REC-P.2109/en)).
- **Inside vehicles**: a radio carried inside a closed vehicle loses about 9 dB, 20 dB in armoured vehicles. Vehicle radios use the vehicle's outside antenna and are not affected.
- **Location**: small, smooth differences from place to place ([ITU-R P.1812](https://www.itu.int/rec/R-REC-P.1812/en) location variability, about 2 dB). Moving a few metres can help; standing still the signal does not flicker.
- **Antennas and power**: every radio has its own transmission power, and every antenna its own [radiation pattern](https://en.wikipedia.org/wiki/Radiation_pattern) by frequency and direction.

Typical ranges on open, flat ground between two standing soldiers (until the signal is lost; clear speech to about 60 % of that): AN/PRC-343 about 0.7 km, AN/PRC-152 and AN/PRC-148 about 13 km, AN/PRC-117F about 19 km. Prone, in woods, in towns and indoors the ranges are shorter, and hills change everything.

The antenna direction for infantry is simulated as being relative to the direction of their back. If radio antenna direction is not ignored (see below) this can be observed by having difficulties receiving transmissions from other players who are prone if you are standing and vice versa as the antennas will be out of alignment.

However it is possible to manually align the antenna by bending it in order to improve signal quality. To keep it as simple as possible, there are only two possible antenna alignments, the player can choose between the two via ACE Interaction Menu or Custom Keybind (default: `CTRL+ALT+UP`). In addition to the manual method, there is always the possibility to activate an automatic antenna alignment via CBA Settings (see below). The current alignment of the antenna is shown in the Arma 3 Stance Indicator.

{% include image.html file="user/antenna_indicator.png" alt="Antenna Alignment shown in Stance Indicator" %}

The radios by default are set up to use maximum transmission power and the frequencies their antennas are best suited for.

On maps whose terrain data cannot be read (encrypted terrains), the ground is taken as running straight between the two radios: everything above still applies except hills.

## Configuration

These can be setup via [CBA Settings](https://github.com/CBATeam/CBA_A3/wiki/CBA-Settings-System).

### Terrain Loss

This setting scales the signal loss that occurs due to terrain (0 = terrain is ignored, 1 = as calculated).

Default value: 1

### Interference

Multiple transmissions on the same frequency can be destructive this setting allows you disable that interference allowing you to hear multiple speakers on the same frequency at once. Otherwise you will hear destructive interference if multiple people are transmitting on the same frequency (if both transmissions are received and one does not dominate the other).

Default value: Enabled

### Full Duplex

This setting allows a radio to broadcast and receive transmissions at the same time. Allowing you to hear others speaker on the same frequency as you talk. It is recommended to disable interference if you enable full duplex.

Default value: Disabled

### Ignore Antenna direction (introduced in v2.2.0)

This setting can be used to disable the simulation of antenna radiation patterns for both the transmitting and receiving radios. It will make all antennas act with perfect omni-directional behaviour.

Default value: Disabled (antenna direction is taken into account)

###  Automatic Antenna direction

This setting enables an automatic antenna alignment to improve signal strength e.g. when being prone.

Default value: Disabled (antenna needs to be aligned manually)

Note: _If the antenna direction is ignored, this setting will have no effect._
