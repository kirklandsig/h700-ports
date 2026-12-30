"""Package only the readable CubeXX launch scripts and their version checker."""
import argparse
import hashlib
import json
import zipfile
from pathlib import Path


HERE = Path(__file__).resolve().parent
PLAYERS = {
    "halo2": ("p1167", "xbox/Halo 2.sh", ("play.sh", "child.sh")),
    "rogue-leader": ("r854", "gamecube/Star Wars - Rogue Squadron II - Rogue Leader.sh", ("play.sh",)),
}


def source(path):
    return path.read_text(encoding="utf-8").encode("utf-8")


def sha(data):
    return hashlib.sha256(data).hexdigest()


def contents(game):
    _, shortcut, local = PLAYERS[game]
    folder = HERE / game
    prefix = "h700-ports/" + game + "/"
    scripts = {prefix + name: source(folder / name) for name in local}
    scripts[prefix + "cubexx_pad.py"] = source(HERE.parent / "halo2" / "cubexx_pad.py")
    scripts["roms/" + shortcut] = source(folder / "shortcut.sh")
    files = {
        "LICENSE": source(HERE.parent / "LICENSE"),
        "README.md": source(folder / "README.md"),
        "update.py": source(HERE / "update.py"),
        "player.json": source(folder / "player.json"),
    }
    spec = json.loads(files["player.json"])
    if spec["folder"] != game or spec["launchers"] != {name: sha(data) for name, data in scripts.items()}:
        raise ValueError(f"Review the launch scripts and update the checksums for {game}.")
    files.update({"files/" + name: data for name, data in scripts.items()})
    return files


def build(game, output):
    files = contents(game)
    filename = f"cubexx-{game}-{PLAYERS[game][0]}-launchers.zip"
    archive = output / filename
    receipt = output / (filename + ".sha256")
    if archive.exists() or receipt.exists():
        raise FileExistsError(f"Choose a new output directory for {game}.")
    with zipfile.ZipFile(archive, "x") as bundle:
        for name, data in sorted(files.items()):
            entry = zipfile.ZipInfo(name, date_time=(2026, 12, 30, 12, 0, 0))
            entry.create_system = 3
            entry.external_attr = (0o100755 if name.endswith((".sh", ".py")) else 0o100644) << 16
            bundle.writestr(entry, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    checksum = sha(archive.read_bytes())
    with receipt.open("xb") as sink:
        sink.write(f"{checksum}  {filename}\n".encode())
    print(filename, checksum)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="Destination directory for ZIP files and checksums")
    args = parser.parse_args()
    args.output.mkdir(exist_ok=True, parents=True)
    for player in PLAYERS:
        build(player, args.output)
