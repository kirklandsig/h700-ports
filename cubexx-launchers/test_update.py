"""Exercise the launcher updater using placeholder files in a temporary directory."""
import io
import json
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest.mock import patch

import pack
import update


class LauncherTest(unittest.TestCase):
    def test_updates(self):
        for game in pack.PLAYERS:
            with self.subTest(game=game), tempfile.TemporaryDirectory() as scratch:
                self.check_player(game, Path(scratch))

    def check_player(self, game, scratch):
        kit = scratch / "kit"
        root = scratch / "mounted SHARE"
        for name, data in pack.contents(game).items():
            entry = kit / name
            entry.parent.mkdir(parents=True, exist_ok=True)
            entry.write_bytes(data)
        manifest = kit / "player.json"
        spec = json.loads(manifest.read_bytes())
        for name in spec["required"]:
            data = b"test file"
            entry = root / name
            entry.parent.mkdir(parents=True, exist_ok=True)
            entry.write_bytes(data)
            if spec["required"][name]:
                spec["required"][name] = pack.sha(data)
        manifest.write_bytes(json.dumps(spec).encode())
        scripts = [root / name for name in spec["launchers"]]
        for entry in scripts:
            entry.parent.mkdir(parents=True, exist_ok=True)
            if entry.name == "play.sh":
                entry.write_bytes(b"old launcher")
        untouched = [root / "saves/keep", next(p.parent for p in scripts if "roms" in p.parts) / "gamelist.xml"]
        for entry in untouched:
            entry.parent.mkdir(parents=True, exist_ok=True)
            entry.write_bytes(b"keep")

        def run(apply):
            with redirect_stdout(io.StringIO()) as output:
                update.refresh(kit, root, apply)
            return output.getvalue()

        self.assertIn("Would update", run(False))
        self.assertFalse((root / "h700-ports" / game / "launcher-backups").exists())
        exe = root / next(name for name in spec["required"] if name.endswith(("/h2arm", "/red_two")))
        exe.write_bytes(b"different player")
        with self.assertRaisesRegex(ValueError, "Different file version"):
            run(True)
        exe.write_bytes(b"test file")
        replace = update.replace_file
        writes = []

        def interrupt_once(path, data):
            writes.append(path)
            if len(writes) == 2:
                raise OSError("simulated write error")
            replace(path, data)

        with patch.object(update, "replace_file", interrupt_once):
            with self.assertRaisesRegex(OSError, "simulated write error"):
                run(True)
        for entry in scripts:
            if entry.name == "play.sh":
                self.assertEqual(entry.read_bytes(), b"old launcher")
            else:
                self.assertFalse(entry.exists())
        self.assertIn("Launchers updated", run(True))
        self.assertIn("already match", run(True))
        for entry in untouched:
            self.assertEqual(entry.read_bytes(), b"keep")


if __name__ == "__main__":
    unittest.main()
