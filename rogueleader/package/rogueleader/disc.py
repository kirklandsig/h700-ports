#!/usr/bin/env python3
"""Finds the disc image of Rogue Leader: disc.py <folder ...>

Prints the path of the first image in the folders that is the release this port was made for (USA, revision 0), whatever its
name. Otherwise it says what is wrong, in words for the player, and ends with 1. The images are only read.
"""

import os
import struct
import sys

ENDINGS = (".iso", ".gcm", ".ciso", ".rvz", ".wia")
RELEASES = {"P": "Europe", "J": "Japan", "F": "France", "D": "Germany", "I": "Italy", "S": "Spain"}
# where the kinds of image that are not a plain copy of the disc keep its first bytes
DISC_AT = {b"CISO": 0x8000, b"RVZ\x01": 0x58, b"WIA\x01": 0x58}
DISC_SIZE = 1459978240
INCOMPLETE = "is incomplete: it ends too soon. Copy it to the SD card again."


def read(file, offset, size):
    file.seek(offset)
    return file.read(size)


def full_size(file, magic):
    """how long the image has to be, from its own tables: a copy that was stopped is shorter"""
    if magic == b"CISO":
        block, = struct.unpack("<I", read(file, 4, 4))
        used = read(file, 8, 0x8000 - 8)
        stored, last = used.count(1), used.rindex(1)
        # (of the disc's last block only what is on the disc may be there)
        return 0x8000 + block * (stored - 1) + min(block, DISC_SIZE - last * block)
    if magic in DISC_AT:
        size, = struct.unpack(">Q", read(file, 0x2C, 8))
        return size if size > 1 << 20 else 1 << 63    # (a size that cannot be: the copy's first part is damaged)
    # a plain copy: to the end of the last file in the disc's list of files
    start, size = struct.unpack(">II", read(file, 0x424, 8))
    table = read(file, start, min(size, 1 << 20))
    count = struct.unpack_from(">I", table, 8)[0]
    if count * 12 > len(table):
        raise ValueError("the list of files is cut")
    return max(offset + length for kind, offset, length in struct.iter_unpack(">B3xII", table[:count * 12]) if not kind)


def problem(path):
    """what is wrong with an image, and whether it is the right one otherwise; or nothing. Another game's is not worth a word."""
    with open(path, "rb") as file:
        magic = read(file, 0, 4)
        header = read(file, DISC_AT.get(magic, 0), 8)
        game = header[:6].decode("latin-1")
        if not game.startswith("GSW"):
            return "", False
        if len(header) < 8:
            return INCOMPLETE, True
        if game != "GSWE64" or header[7]:
            release = RELEASES.get(game[3], game) if game != "GSWE64" else "USA, a later revision"
            return f"is another release of the game ({release}). This port needs the USA disc, revision 0.", False
        try:
            whole = full_size(file, magic) <= file.seek(0, os.SEEK_END)
        except (struct.error, ValueError):
            whole = False
        return None if whole else (INCOMPLETE, True)


def main():
    others = []
    for folder in sys.argv[1:]:
        try:
            names = sorted(os.listdir(folder))
        except OSError:
            continue
        for name in names:
            path = os.path.join(folder, name)
            if not name.lower().endswith(ENDINGS) or name.startswith("._") or not os.path.isfile(path):
                continue
            try:
                wrong = problem(path)
            except OSError as error:
                wrong = f"cannot be read: {error.strerror or error}.", True
            if wrong is None:
                print(os.path.realpath(path))
                return
            if wrong[0]:
                # (the closest to what is needed comes first)
                others.insert(0 if wrong[1] else len(others), f"{name} {wrong[0]}")
    print(others[0] if others else "Copy your disc image of Star Wars Rogue Squadron II: Rogue Leader for the GameCube (USA, revision 0; an "
          f".iso, .gcm, .ciso, .rvz or .wia file) into this folder, then start the game again:\n\n{os.path.realpath(sys.argv[1])}")
    sys.exit(1)


main()
