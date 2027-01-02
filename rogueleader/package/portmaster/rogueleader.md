## Notes

Thanks to gminustwo for [Red Two](https://github.com/gminustwo/red_two), the native port of Rogue Leader that this one is built from, and to Producdevity for [Starlet](https://github.com/Producdevity/starlet), whose graphics code its renderer started from. This version for the Allwinner H700 handhelds is in [h700-ports](https://github.com/kirklandsig/h700-ports/tree/main/rogueleader); its page has the measured frame rates and the known problems.

Copy your disc image of the USA release (revision 0; an `.iso`, `.gcm`, `.ciso`, `.rvz` or `.wia` file) into `ports/rogueleader`. It has to stay there: the game reads it while you play. At the first start the handheld makes the game's program from it and prepares the graphics, which takes about ten minutes and happens once; if it is interrupted, the next start goes on from there. The log of each start is `ports/rogueleader/log.txt`, and the saves are in `ports/rogueleader/data`.

## Controls

| Button | Action |
|--|--|
| Left stick (or D-pad, on a handheld without sticks) | Steer |
| Bottom face button | Fire lasers, accept |
| Right face button | Torpedoes, bombs and other second weapons, back |
| Left face button | Change the view |
| Top face button | Targeting computer |
| R2 | Throttle |
| L2 | Brake, S-foils |
| L1, R1 | Hold and steer to roll |
| D-pad | Orders to your wingmen |
| Right stick | Look around |
| Start | Pause |
| Select | Settings, cheats and saved states |
| Select + R1, Select + L1 | Save a state, load it |
| Select + Start | Quit |

## Compile

See [the port's page](https://github.com/kirklandsig/h700-ports/tree/main/rogueleader#build-it-yourself).
