# Rogue Leader R854 launcher update

This package updates the launch scripts and controller mapping for an **existing** Rogue Leader R854 setup on an Anbernic RG CubeXX with Knulli. It does not contain a game executable, disc data, artwork, libraries, profiles or shader caches. The original disc alone is insufficient. The update targets the handheld's normal gamepad mode.

## Before you start

Use an existing Knulli installation with the gamecube system enabled, the game in `h700-ports/rogue-leader`, the shared H700 helpers in `h700-ports/common`, and your own game data. Keep your save backup. The updater checks the executable and required files first. It never rewrites the executable, game data, settings, game lists or saves.

The expected SHA-256 of `h700-ports/rogue-leader/red_two` is `5d84ca694d85f7233e00092ae9e508939cbd14288c5f52a747e2f1ba23c694f0`.

## Check or update the launcher

1. Shut down the handheld completely and put the card in your computer. Extract this ZIP to a folder on your computer.
2. From that folder, run the check with Python 3.9 or later. On Windows, use `py -3 update.py E:\` with your SHARE drive letter. On Linux, use `python3 update.py /media/$USER/SHARE` with the correct mount point. The check makes no changes.
3. If the check passes and lists changes, run the same command with ` --apply` at the end. Existing scripts are saved under `h700-ports/rogue-leader/launcher-backups`. To undo an update, copy the saved files back to their matching paths on the powered-off card.
4. Eject the card safely. Boot Knulli, open Rogue Leader from the GameCube menu, and hold FN and Start to return to the menu.

If a file is missing or the version differs, stop and check the folder layout against `player.json`. Do not rename an unrelated build to force a match. Report the handheld model, Knulli version, player ID and where the failure happened. Keep game files and personal data out of public reports.

Neither sustained 30 fps nor a complete playthrough has been verified. The controller helper comes from [H700 Ports](https://github.com/kirklandsig/h700-ports/tree/436b1cb3224c5e54fd74c448aab31c7a6aabf66d/halo2). Source files are supplied under the GNU GPL v3. See LICENSE.
