"""Compare per-tick motion logs from the Linux and Orbis gameplay loops."""
import argparse
import math
from pathlib import Path


FIELDS = ("x", "y", "z", "yaw", "vertical_velocity", "stride", "grounded", "contacts", "room")


def samples(path):
    previous = 0
    with path.open(errors="replace") as stream:
        for line in stream:
            if not line.startswith("route motion "):
                continue
            tick, *values = line.split()[2:]
            tick = int(tick)
            row = [float(v) for v in values[:6]] + [int(v) for v in values[6:]]
            if tick != previous + 1 or len(row) != len(FIELDS) or not all(map(math.isfinite, row)):
                raise ValueError(f"invalid motion sample in {path} at tick {tick}")
            previous = tick
            yield row


def compare(reference, replay, tolerance):
    left, right = samples(reference), samples(replay)
    count = 0
    first = {}
    while True:
        a, b = next(left, None), next(right, None)
        if a is None or b is None:
            complete = a is None and b is None and count > 0
            break
        count += 1
        for i, name in enumerate(FIELDS):
            difference = abs(a[i] - b[i])
            if name == "yaw":
                difference = abs(math.remainder(a[i] - b[i], 360))
            if difference > (tolerance if i < 6 else 0) and name not in first:
                first[name] = (count, a[i], b[i])
    print(f"Compared {count} contiguous ticks, equal trace lengths={complete}")
    for name, (tick, a, b) in sorted(first.items(), key=lambda item: item[1][0]):
        print(f"{name} first differs at tick {tick}: {a} vs {b}")
    return complete and not first


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path)
    parser.add_argument("replay", type=Path)
    parser.add_argument("--tolerance", type=float, default=0.001)
    args = parser.parse_args()
    if not math.isfinite(args.tolerance) or args.tolerance < 0:
        parser.error("--tolerance must be finite and nonnegative")
    raise SystemExit(0 if compare(args.reference, args.replay, args.tolerance) else 1)
