"""Generate an opt-in rigid player preview profile from resolved live topology.
No source assets, names of players, or unrelated log data are exported.
The transform basis and rotation convention must be independently calibrated.
"""
import argparse
import math
import re
from pathlib import Path

# Provisional rigid-limb correspondence, NOT articulated mesh parity.
MAPPING = {
    "root": "Root", "waist": "Torso", "body": "Chest", "head": "Head",
    "rightleg": "Thigh_R", "leftleg": "Thigh_L",
    "rightarm": "Arm_R", "leftarm": "Arm_L",
    "rightitem": "Tool_R", "leftitem": "Tool_L",
}
STOCK_NAMES = set(MAPPING) | {
    "cape", "jacket", "leftpants", "rightpants",
    "leftsleeve", "rightsleeve", "hat",
}
STATUS = re.compile(r"EPIC_RIG_STATUS type=player hierarchy=(-?\d+) resolved=(true|false)\s*$")
PARENT = re.compile(r"EPIC_RIG_PARENT type=player hierarchy=(-?\d+) index=(\d+) name=(\S+) parent=(-?\d+)\s*$")
SOURCE = re.compile(r"Epic Fight: source joint (\S+) id=(\d+) parent=(-?\d+)\s*$")


def parse(lines):
    groups = {}
    source = {}
    for line in lines:
        if "[fABs Epic Fight]" not in line and "[EpicFightLeviLamina]" not in line:
            continue
        match = SOURCE.search(line)
        if match:
            name, idx, parent = match.groups()
            idx, parent = int(idx), int(parent)
            if idx in source and source[idx] != (name, parent):
                raise ValueError("conflicting source joint records")
            source[idx] = (name, parent)
        match = STATUS.search(line)
        if match:
            key, resolved = match.groups()
            if key in groups:
                raise ValueError("repeated player hierarchy; use one launch log")
            groups[key] = {} if resolved == "true" else None
        match = PARENT.search(line)
        if match:
            key, idx, name, parent = match.groups()
            idx, parent = int(idx), int(parent)
            if key not in groups or groups[key] is None or idx in groups[key]:
                raise ValueError("unexpected or duplicate parent record")
            if idx >= 128:
                raise ValueError("oversized player hierarchy")
            groups[key][idx] = (name, parent)
    return source, groups


def topology(records):
    if not records or len(records) > 128 or set(records) != set(range(len(records))):
        raise ValueError("incomplete hierarchy")
    if len({name for name, _ in records.values()}) != len(records):
        raise ValueError("duplicate bone name")
    order = []
    active, done = set(), set()

    def visit(i):
        if i in done:
            return
        if i in active or i not in records:
            raise ValueError("invalid or cyclic hierarchy")
        active.add(i)
        p = records[i][1]
        if p < -1:
            raise ValueError("unresolved parent index")
        if p >= 0:
            visit(p)
        active.remove(i)
        done.add(i)
        order.append(i)

    for i in sorted(records):
        visit(i)
    return order


def select(source, groups):
    topology(source)
    if not set(MAPPING.values()) <= {name for name, _ in source.values()}:
        raise ValueError("required original biped joints missing")
    candidates = [
        (key, records) for key, records in groups.items()
        if records and {name for name, _ in records.values()} == STOCK_NAMES
    ]
    if len(candidates) != 1:
        raise ValueError("expected exactly one resolved 17-bone stock player hierarchy")
    key, records = candidates[0]
    order = topology(records)
    indices = {i: j for j, i in enumerate(order)}
    rows = []
    for i in order:
        name, parent = records[i]
        rows.append((name, -1 if parent == -1 else indices[parent], MAPPING.get(name, "-")))
    return key, rows


def profile(rows, basis, slot, units):
    if slot not in (0, 1, 2) or units not in ("degrees", "radians"):
        raise ValueError("explicit rotation slot and units required")
    if len(basis) != 9 or not all(math.isfinite(x) for x in basis):
        raise ValueError("basis must contain nine finite numbers")
    for i in range(3):
        for j in range(3):
            dot = sum(basis[i*3+k]*basis[j*3+k] for k in range(3))
            if abs(dot - (1 if i == j else 0)) > 1e-7:
                raise ValueError("basis must be orthonormal")
    return "\n".join([
        f"EFRP1 {slot} {units} " + " ".join(format(x, ".12g") for x in basis) + f" {len(rows)}",
        *(f"{name} {parent} {joint}" for name, parent, joint in rows),
    ]) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--output", type=Path, help="explicit opt-in; refuses overwrite")
    parser.add_argument("--basis", type=float, nargs=9)
    parser.add_argument("--slot", type=int, choices=(0, 1, 2))
    parser.add_argument("--units", choices=("degrees", "radians"))
    parser.add_argument("--confirm-convention", action="store_true",
                        help="only after independent in-game Euler/basis calibration")
    args = parser.parse_args()
    try:
        with args.log.open(encoding="utf-8-sig", errors="replace") as f:
            source, groups = parse(f)
        key, rows = select(source, groups)
        print(f"Resolved stock player hierarchy {key}: {len(rows)} bones")
        for name, parent, joint in rows:
            print(name, parent, joint)
        if args.output:
            if not args.confirm_convention or args.basis is None:
                raise ValueError("explicit confirmed convention and basis required")
            content = profile(rows, args.basis, args.slot, args.units)
            with args.output.open("x", encoding="ascii") as f:
                f.write(content)
            print("Experimental rigid preview profile written; not full animation parity.")
        else:
            print("Report only: no profile written.")
    except (OSError, ValueError) as exc:
        parser.exit(1, f"Calibration rejected: {exc}\n")


if __name__ == "__main__":
    main()
