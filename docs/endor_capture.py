"""Check and summarize the added cost of private renderer input copies in Endor."""
import csv
from pathlib import Path
from statistics import mean


def read_capture(path):
    groups = {}
    previous = {}
    with path.open(newline="", encoding="utf-8") as stream:
        rows = csv.DictReader(stream)
        header = ("run mode frame draws array_bytes palette_bytes texture_bytes held_bytes "
                  "added_bytes staged_bytes array_ns palette_ns texture_ns bridge_wait_ns drain_ns")
        if rows.fieldnames != header.split():
            raise ValueError("Unexpected capture columns")
        for row in rows:
            run = row.pop("run")
            r = {key: int(value) for key, value in row.items()}
            mode, frame = r["mode"], r["frame"]
            if run not in ("copy", "reuse") or mode not in (1, 2, 3):
                raise ValueError("Unknown run or mode")
            if min(r.values()) < 0 or frame <= previous.get(run, 0) or frame % 12 != 4 * mode - 3:
                raise ValueError("Invalid value or sample order")
            previous[run] = frame
            if r["draws"] < 8000 or r["staged_bytes"] > 16 * 1024**2 or r["staged_bytes"] % 64:
                raise ValueError("Invalid fleet load or storage use")
            if (mode != 3 or run != "reuse") and (r["held_bytes"] or r["added_bytes"]):
                raise ValueError("Unexpected texture reuse")
            if r["held_bytes"] > r["texture_bytes"] or r["added_bytes"] % 4096:
                raise ValueError("Inconsistent texture accounting")
            staged = r["array_bytes"] + r["palette_bytes"] if mode > 1 else 0
            if mode == 3:
                staged += r["texture_bytes"] - r["held_bytes"]
            if r["staged_bytes"] < staged or (mode == 1 and r["staged_bytes"]):
                raise ValueError("Inconsistent staged byte count")
            groups.setdefault((run, mode), []).append(r)
    return groups


def main():
    groups = read_capture(Path(__file__).with_name("endor-capture.csv"))
    print("Run / mode / frames / draws / arrays ms / textures ms / queue wait ms / bridge wait ms")
    expected = {
        ("copy", 1): 30, ("copy", 2): 29, ("copy", 3): 28,
        ("reuse", 1): 23, ("reuse", 2): 22, ("reuse", 3): 23,
    }
    if {key: len(rows) for key, rows in groups.items()} != expected:
        raise ValueError("Incomplete fleet recording")
    for key in expected:
        rows = groups[key]
        times = [mean(r[col] for r in rows) / 1e6
                 for col in ("array_ns", "texture_ns", "drain_ns", "bridge_wait_ns")]
        print(*key, len(rows), round(mean(r["draws"] for r in rows)),
              *(f"{t:.2f}" for t in times))
        if key == ("reuse", 3):
            held, size = [mean(r[k] for r in rows) / 1024 for k in ("held_bytes", "texture_bytes")]
            print(f"Textures already held averaged {held:.1f} of {size:.1f} KiB ({100 * held / size:.2f}%).")


if __name__ == "__main__":
    main()
