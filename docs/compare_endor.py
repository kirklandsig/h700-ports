"""Compare controlled Endor fleet frames with the same draw-count distribution."""
import argparse
from collections import defaultdict
from statistics import fmean

from check_renderer import intervals, read


def collect(groups, rows, names):
    """Match each selected game thread sample to one display interval."""
    result = {name: [] for name in names}
    order = {}
    for name in result:
        if (name, "flight") not in groups:
            raise ValueError(f"No flight for {name}")
        order[name] = iter(
            (segment, i, after - before)
            for segment, times in enumerate(groups[name, "flight"], 1)
            for i, (before, after) in enumerate(zip(times, times[1:]), 1)
        )
    for name, *fields in rows:
        if name not in result:
            continue
        segment, i, draws, wall, cpu, draw, gx, fifo, submit, submit_cpu = map(int, fields)
        expected = next(order[name], None)
        if not expected or (segment, i) != expected[:2]:
            raise ValueError(f"Unmatched sample in {name} at {segment}/{i}")
        if min(draws, wall, cpu, draw, gx, fifo, submit, submit_cpu) < 0 or draw > cpu:
            raise ValueError(f"Invalid thread sample in {name} at {segment}/{i}")
        if draws >= 8000:
            result[name].append((expected[2], draws, cpu, draw, fifo))
    for name, remaining in order.items():
        if next(remaining, None):
            raise ValueError(f"Missing samples in {name}")
    return result


def shared(runs):
    """Use the smallest frame count per shared 100-draw bin as its weight."""
    if len(runs) < 2:
        raise ValueError("Choose at least two different runs")
    tables = {}
    for name, frames in runs.items():
        bins = defaultdict(list)
        for elapsed, draws, cpu, draw, fifo in frames:
            bins[draws // 100].append(
                (elapsed, draws, cpu, draw, fifo, int(elapsed * 30 > 1_000_000_000))
            )
        tables[name] = bins
    common = sorted(set.intersection(*(set(t) for t in tables.values())))
    if not common:
        raise ValueError("No common fleet load in the selected runs")
    weights = {k: min(len(t[k]) for t in tables.values()) for k in common}
    weight = sum(weights.values())
    result = {}
    for name, table in tables.items():
        def mean(column):
            return sum(weights[k] * fmean(x[column] for x in table[k]) for k in common) / weight

        result[name] = dict(
            frames=len(runs[name]), bins=len(common), weight=weight, draws=mean(1),
            ms=mean(0) / 1e6, cpu_ms=mean(2) / 1e6, draw_ms=mean(3) / 1e6,
            fifo_ms=mean(4) / 1e6, late_pct=100 * mean(5),
        )
    return result


def compare(names):
    groups = intervals(read("renderer-gaps.csv", "run section segment interval elapsed_ns"))
    rows = read("endor-threads.csv",
                "run segment interval draws game_wall_ns game_cpu_ns draw_cpu_ns "
                "gx_wait_ns fifo_wait_ns submit_wall_ns submit_cpu_ns")
    return shared(collect(groups, rows, names))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runs", nargs="+", help="Run names from endor-threads.csv")
    try:
        results = compare(parser.parse_args().runs)
    except ValueError as error:
        parser.error(str(error))
    for label, values in results.items():
        print(label, *(f"{key}={value:.2f}" if isinstance(value, float) else f"{key}={value}"
                       for key, value in values.items()))
