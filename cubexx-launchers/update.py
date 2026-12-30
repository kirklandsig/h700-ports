#!/usr/bin/env python3
"""Verify a matching player and optionally refresh its launch scripts on an offline Knulli SHARE partition."""
import argparse
import hashlib
import json
import os
import sys
import tempfile
from pathlib import Path, PurePosixPath


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()


def location(root, name):
    rel = PurePosixPath(name)
    if not rel.parts or rel.is_absolute() or ".." in rel.parts or "\\" in name or ":" in name:
        raise ValueError("Invalid relative path")
    p = root.joinpath(*rel.parts)
    if p.is_symlink() or p.resolve() != p:
        raise ValueError(f"Expected an ordinary path for {name}")
    return p


def require(path, label, checksum=None):
    if not path.is_file() or not path.stat().st_size:
        raise ValueError(f"Missing {label}")
    if checksum and digest(path) != checksum:
        raise ValueError(f"Different file version for {label}")


def replace_file(dest, data):
    fd, name = tempfile.mkstemp(dir=dest.parent, prefix=".launcher-")
    temp = Path(name)
    try:
        with os.fdopen(fd, "wb") as stream:
            stream.write(data)
            stream.flush()
            os.fsync(stream.fileno())
        if os.name == "posix":
            try:
                temp.chmod(0o755)
            except PermissionError:
                if not os.access(temp, os.X_OK):
                    raise
        os.replace(temp, dest)
    finally:
        if temp.exists():
            temp.unlink()


def refresh(package, root, apply=False):
    spec = json.loads((package / "player.json").read_text(encoding="utf-8"))
    game = spec["folder"]
    table = {
        "halo2": ("xbox", "Halo 2.sh", ("play.sh", "child.sh")),
        "rogue-leader": ("gamecube", "Star Wars - Rogue Squadron II - Rogue Leader.sh", ("play.sh",)),
    }
    system, shortcut, local = table[game]
    prefix = "h700-ports/" + game + "/"
    menu = "roms/" + system + "/" + shortcut
    allow = {prefix + n for n in local} | {prefix + "cubexx_pad.py", menu}
    if set(spec["launchers"]) != allow:
        raise ValueError("Unexpected launcher list")
    if not root.is_dir():
        raise ValueError("Choose the root of the mounted SHARE volume")
    for rel, checksum in spec["required"].items():
        require(location(root, rel), rel, checksum)
    changes = []
    for rel, checksum in spec["launchers"].items():
        source = location(package / "files", rel)
        require(source, rel, checksum)
        target = location(root, rel)
        if not target.parent.is_dir():
            raise ValueError(f"Missing folder for {rel}")
        old = None
        if target.exists():
            if not target.is_file() or target.stat().st_nlink != 1 or target.stat().st_size > 131072:
                raise ValueError(f"Unexpected launcher at {rel}")
            old = target.read_bytes()
        new = source.read_bytes()
        if old != new:
            changes.append((rel, target, old, new))
    print(f"Verified {spec['name']} and its required files")
    if not changes:
        print("Launchers already match")
        return
    for rel, _, _, _ in changes:
        print(f"Would update {rel}")
    if not apply:
        print("Check complete. No files changed.")
        return
    if Path("/userdata").exists() and root.samefile("/userdata"):
        raise ValueError("Apply the update from a computer with the handheld powered off.")
    dest = location(root, prefix + "launcher-backups")
    dest.mkdir(exist_ok=True)
    backup = Path(tempfile.mkdtemp(prefix="previous-", dir=dest))
    for rel, _, old, _ in changes:
        if old is not None:
            copy = location(backup, rel)
            copy.parent.mkdir(parents=True, exist_ok=True)
            copy.write_bytes(old)
            if copy.read_bytes() != old:
                raise OSError("Could not verify backup")
    print(f"Saved earlier launchers under {backup.relative_to(root)}")
    done = []
    try:
        for rel, target, old, new in changes:
            if (target.read_bytes() if target.exists() else None) != old:
                raise ValueError(f"Another program changed {rel}")
            replace_file(target, new)
            done.append((target, old))
            if target.read_bytes() != new:
                raise OSError(f"Readback failed for {rel}")
    except BaseException:
        for target, old in reversed(done):
            if old is None:
                target.unlink()
            else:
                replace_file(target, old)
        raise
    print("Launchers updated. Safely eject the card before removing it.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("share", type=Path, help="Root of the mounted Knulli SHARE volume")
    parser.add_argument("--apply", action="store_true", help="Back up and replace the listed launchers")
    args = parser.parse_args()
    try:
        refresh(Path(__file__).resolve().parent, args.share.resolve(), args.apply)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        sys.exit(f"Update stopped. {exc}")


if __name__ == "__main__":
    main()
