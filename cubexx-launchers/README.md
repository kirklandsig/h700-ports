# RG CubeXX launchers for Knulli

**Only for the two test players named here.** For the games themselves take the releases: [Halo 2](https://github.com/kirklandsig/halo-2-anbernic-h700/releases), [Rogue Leader](https://github.com/kirklandsig/h700-ports/releases). They bring their own launchers.

These scripts start [Halo 2 P1167](halo2/) and [Star Wars Rogue Squadron II: Rogue Leader R854](rogue-leader/) from their console menus using the handheld controls. Each update requires the matching player, game files, libraries and common H700 helpers already installed. The ZIP files contain only launcher source, instructions and a version check. They cannot install a game on a fresh card.

## Update an existing installation

Download the matching ZIP and its SHA-256 file from the [launcher release](https://github.com/kirklandsig/h700-ports/releases/tag/cubexx-launchers-20261230). Compare the checksum, extract the ZIP to your computer and follow its README. Use a fully powered-off card.

On Windows, use your SHARE drive letter in place of E in the following check.

```powershell
py -3 update.py E:\
```

On Linux, use the actual SHARE mount point.

```sh
python3 update.py /media/$USER/SHARE
```

Read the proposed changes. Use the same command with `--apply` to back up and replace those launchers. The tool refuses a different player version. It leaves the player, game data, menu metadata and saves in place. Eject the card safely. Use **FN + Start** to return to Knulli during play.

## Check and package the source

Use Python 3.9 or newer with a checkout of this repository. Run these commands from the repository root. The tests use temporary files and require no handheld or game data.

```sh
python3 -B cubexx-launchers/test_update.py
python3 -B cubexx-launchers/pack.py build/launchers
```

The packer verifies each script against the corresponding `player.json`. It takes the shared controller helper from [halo2/cubexx_pad.py](../halo2/cubexx_pad.py) and includes the repository [license](../LICENSE). Use an empty output folder to avoid replacing older packages.

The Halo 2 launcher uses the Xbox menu and the normal campaign controls. The Rogue Leader launcher uses the GameCube menu and ordinary graphics completion during play. These packages do not change combat performance. Both games can drop below 30 fps. A complete playthrough is unverified.
