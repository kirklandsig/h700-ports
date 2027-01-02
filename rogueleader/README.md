# Star Wars Rogue Squadron II: Rogue Leader on H700 handhelds

The GameCube game as a native program for the RG CubeXX, RG40XX H, RG35XX H and other Allwinner H700 handhelds: every mission at a steady 30 fps or more on an RG CubeXX, at the console's full resolution, without emulation and without overclocking.

**Whose work this is:** the port itself is [Red Two](https://github.com/gminustwo/red_two) by **gminustwo**, who turned the game into a native program for computers and phones. Our graphics code started from [Starlet](https://github.com/Producdevity/starlet) by **Producdevity**. Our part is making it fast enough for the four small cores and the Mali-G31 of these handhelds, the controls and the packages. If you like it, please star their projects.

## What you need

- Your own disc, **USA, revision 0** (`GSWE64`), as an `.iso`, `.gcm`, `.ciso`, `.rvz` or `.wia` file. The name does not matter.
- A handheld with the Allwinner H700 and a 64-bit custom firmware with ARM's Mali driver. We test with [Knulli](https://knulli.org/) on an RG CubeXX.
- 1.6 GB free for the image and 350 MB for the game.

Nothing of the game is in the download. Your handheld makes the game's program from your own disc image at the first start.

## Install on Knulli

On Knulli the card's user partition is `/userdata`; over the network it is `\\KNULLI\share` (switch SAMBA on first, in **System Settings**, **Services**).

1. Download `h700-rogueleader-….zip` from [Releases](../../../releases) and unpack it. It holds the folder `h700-ports` and the launcher.
2. Copy `h700-ports` to `/userdata/h700-ports`. It brings `rogueleader` and `common`, and both are needed.
3. Copy your disc image into `h700-ports/rogueleader`.
4. Copy the launcher `Star Wars - Rogue Squadron II - Rogue Leader.sh` to `/userdata/roms/ports` and update the game list.
5. Start it. The first start takes about ten minutes: the handheld makes the game's program from your disc image, then prepares the graphics. This happens once. Keep it on, and plugged in if the battery is low. If it is interrupted, the next start goes on from there.

[It can also have its place in a GameCube section](../README.md#a-wii-gamecube-3ds-or-xbox-section-in-the-menu), with box art.

## Install with PortMaster

1. Download `rogueleader.zip` from [Releases](../../../releases) and copy it, as it is, into the `autoinstall` folder of PortMaster (on Knulli: `/userdata/system/.local/share/PortMaster/autoinstall`).
2. Open PortMaster once. It installs the game into Ports.
3. Copy your disc image into `ports/rogueleader` and start Rogue Leader from Ports. Here, too, the first start takes about ten minutes.

If it goes back to the menu, the reason is on the screen for a minute, or in `log.txt` in the game's folder.

## Controls

| Handheld | Game |
| --- | --- |
| Left stick | Steer |
| B (bottom) | Fire lasers, accept |
| A (right) | Torpedoes, bombs and other second weapons, go back |
| Y (left) | Change the view |
| X (top) | Targeting computer |
| R2 | Throttle; all the way: close the S-foils |
| L2 | Brake; all the way: open the S-foils |
| L1 or R1 with the left stick | Roll |
| D-pad | Orders to your wingmen |
| Right stick | Look around |
| Start | Pause |
| Select | Settings, controls, cheats and saved states |
| Select + R1, Select + L1 | Save a state, load it |
| FN + Start | Quit (with PortMaster: Select + Start) |

On a handheld without analog sticks the D-pad steers; orders to wingmen and looking around then have no button.

Saves are in the folder `data` beside the game: `h700-ports/rogueleader/data`, or `ports/rogueleader/data` with PortMaster. A saved state (Select + R1) belongs to the version that made it: after an update go on from the game's own saves.

## How fast is it?

Measured on one RG CubeXX at its normal 1.5 GHz, with the player's program, in flights that a script flew. What counts is the time in which the ship can be steered; cutscenes and loading are left out. The game runs at 60 fps where the handheld keeps that up and at 30 where it does not; an average in between means that it changed. In Imperial Academy Heist, Strike at the Core and Triumph of the Empire the script loses within seconds. Some of the flights there used the cheat against damage, and one went on into the tunnels of Strike at the Core, where the ship soon got stuck on a wall.

| Mission | In flight | Average | Late pictures | Longest |
| --- | ---: | ---: | ---: | ---: |
| Tatooine Training | 143 s | 46.7 fps | 0 | 35 ms |
| Death Star Attack | 126 s | 53.2 fps | 0 | 34 ms |
| Ison Corridor Ambush | 122 s | 59.9 fps | 1 (0.01 %) | 100 ms |
| Battle of Hoth | 108 s | 30.0 fps | 0 | 36 ms |
| Prisons of the Maw | 122 s | 41.6 fps | 0 | 39 ms |
| Razor Rendezvous | 70 s | 59.7 fps | 1 (0.02 %) | 50 ms |
| Vengeance on Kothlis | 116 s | 36.0 fps | 0 | 38 ms |
| Imperial Academy Heist | 118 s | 33.4 fps | 1 (0.03 %) | 42 ms |
| Raid on Bespin | 127 s | 34.0 fps | 1 (0.02 %) | 200 ms |
| Battle of Endor | 88 s | 59.9 fps | 1 (0.02 %) | 83 ms |
| Strike at the Core | 150 s | 30.8 fps | 1 (0.02 %) | 50 ms |
| Death Star Escape | 144 s | 60.0 fps | 0 | 33 ms |
| The Asteroid Field | 106 s | 30.3 fps | 0 | 41 ms |
| Endurance | 133 s | 58.9 fps | 2 (0.03 %) | 54 ms |
| Triumph of the Empire | 179 s | 54.2 fps | 6 (0.06 %) | 71 ms |
| Revenge on Yavin | 98 s | 29.9 fps | 8 (0.27 %) | 51 ms |

At 30 fps a picture stays for two refreshes of the screen; it is late when it stays for a third.

## Known problems

- Tested on one RG CubeXX with Knulli. The other handhelds have the same chip but have not been tried.
- Our flights cover a minute or more of each mission (the table says how long). With a test switch that wins a mission we went through its results to the next one, also after a new start, and from the last mission through the ending to the credits. A full playthrough remains to be done.
- Something that the game shows for the very first time can hold the picture up for a moment. It is prepared then and kept, so it happens once. The first start already prepares what our flights have met.
- The picture is 4:3. The RG28XX, whose screen is mounted sideways, is not supported.
- Texture packs, online co-op and achievements of Red Two are not part of this version.

## Build it yourself

[`build.sh`](build.sh) makes the port from published sources and our changes. It needs no disc: the game's own code is made on the handheld. On Ubuntu 24.04, also inside WSL:

```sh
sudo apt install git curl patch xz-utils python3 cmake ninja-build clang lld llvm g++
cd rogueleader
bash build.sh
```

That takes two to three minutes. [BUILD.md](BUILD.md) has the details. [`package`](package) has the launchers of the two downloads.

## Sources and licenses

The program as a whole is under the [GPL-3.0](../LICENSE), because Starlet is; Red Two itself is under the MIT license. [LICENSES.md](LICENSES.md) lists every part with its author and license. Each download has the full texts in its folder `licenses`.

Nothing of the game is in this repository or in the downloads, neither its code nor its data. The handheld makes the game's code from your own disc image, with a compiler that comes with the port: [LLVM](https://llvm.org), under the Apache License 2.0 with LLVM exceptions. What it makes belongs to the game's owners like the disc itself, so keep it to yourself. `programs.list` in the downloads names the combinations of graphics settings that the game uses, so that the first start can prepare the shaders for them.

Star Wars and Rogue Leader are trademarks of Lucasfilm Ltd. This project has no connection to Lucasfilm or Nintendo.
