---
title: Antenna Mast
---

The OE-254/GRC is a VHF antenna on a 12 m mast. One soldier carries it packed in its transit bag, worn as a backpack, and sets it up where the squad or the command post needs reach. The higher antenna sees over terrain and trees that stop a radio on your back.

## Using it

1. Wear the bag `TRE_OE254_Bag` ("OE-254/GRC antenna mast (packed)"). It weighs 19 kg and has no room for anything else.
2. Choose **Set up antenna mast**: with ACE under Self Interaction → Equipment, without ACE in the scroll menu. You see the mast in front of you, and it moves as you walk and turn. Nobody else sees it, and no time runs yet.
   - **Green:** it can stand there. You also see how long the work takes, and a circle on the ground as wide as the cable is long.
   - **Red:** it cannot, and you see why. If there is a free spot within about 14 m, it is marked.
   - **Left click** starts the work, **right click** cancels.
3. Go to the mast and choose **Connect**. Without ACE, this connects the radio you have selected.
4. Stay within 14 m, the length of the cable that is left at the foot of the mast. Going further disconnects the radio.
5. To take it down, choose **Pack antenna mast**. You need a free back.

Setting up and packing take 60 seconds each. A teammate within 6 m saves 40%. The server can change the time; the real mast takes one person about 15 minutes.

The mast needs dry, fairly level ground (up to about 20 degrees), free sky above, and 3 m to the next mast. All four guy ropes have to reach the ground: the mast turns by itself if that helps, and on bumpy slopes you may have to try another spot. Keep the spot clear until the mast stands: it is checked again at the end. It can be destroyed; the radio then goes back to its own antenna.

## Radios

AN/PRC-77, AN/PRC-117F, AN/PRC-148, AN/PRC-152, AN/PRC-163 and SEM 70. One radio at a time.

The antenna is made for **30 to 88 MHz**. Above that it gets steadily worse. On some UHF channels the radio's own antenna is stronger, but the height of the mast usually makes up for it.

The mast improves the connected radio only. It does not repeat other radios' transmissions.

## For mission makers

Put `TRE_OE254_Bag` in a crate or on a unit, or place the finished mast `TRE_OE254` in Eden or Zeus.

```sqf
player addBackpack "TRE_OE254_Bag";
```
