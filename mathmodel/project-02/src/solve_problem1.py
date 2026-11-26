from __future__ import annotations

from dataclasses import dataclass
from itertools import product


@dataclass
class Solution:
    total_thickness: int
    truck_a: tuple[int, ...]
    truck_b: tuple[int, ...]
    total_weight: int
    truck_a_thickness: int
    truck_b_thickness: int
    truck_a_weight: int
    truck_b_weight: int
    truck_a_special: int
    truck_b_special: int


THICKNESS = (487, 520, 613, 720, 487, 520, 640)  # 0.1 cm
WEIGHT = (2000, 3000, 1000, 500, 4000, 2000, 1000)  # kg
QUANTITY = (8, 7, 9, 6, 6, 4, 8)
TRUCK_THICKNESS_CAP = 10200  # 1020 cm, in 0.1 cm
TRUCK_WEIGHT_CAP = 40000  # kg
SPECIAL_THICKNESS_CAP = 3027  # 302.7 cm, in 0.1 cm
SPECIAL = (False, False, False, False, True, True, True)


def solve() -> Solution:
    best: Solution | None = None

    # An allocation filling both trucks attains the absolute upper bound.
    full_trucks = []
    tails = [
        tail for tail in product(*(range(q + 1) for q in QUANTITY[4:]))
        if sum(x * t for x, t in zip(tail, THICKNESS[4:])) <= SPECIAL_THICKNESS_CAP
    ]
    for ordinary in product(*(range(q + 1) for q in QUANTITY[:4])):
        for tail in tails:
            counts = ordinary + tail
            if sum(x * t for x, t in zip(counts, THICKNESS)) != TRUCK_THICKNESS_CAP:
                continue
            if sum(x * w for x, w in zip(counts, WEIGHT)) <= TRUCK_WEIGHT_CAP:
                full_trucks.append(counts)
    for a in full_trucks:
        for b in full_trucks:
            if all(x + y <= q for x, y, q in zip(a, b, QUANTITY)):
                return _make_solution(a, b)

    # Process high-value items first so the branch-and-bound incumbent improves early.
    order = tuple(sorted(range(7), key=lambda i: THICKNESS[i] / WEIGHT[i], reverse=True))
    ordered_remaining = [QUANTITY[i] for i in order]
    ordered_thickness = [THICKNESS[i] for i in order]
    ordered_weight = [WEIGHT[i] for i in order]
    ordered_special = [SPECIAL[i] for i in order]

    # A feasible starting point: fill each truck greedily by thickness density.
    state = [[0] * 7 for _ in range(2)]
    for idx in order:
        for _ in range(QUANTITY[idx]):
            for truck in (0, 1):
                t = sum(state[truck][j] * THICKNESS[j] for j in range(7))
                w = sum(state[truck][j] * WEIGHT[j] for j in range(7))
                s = sum(state[truck][j] * THICKNESS[j] for j in range(4, 7))
                if (
                    t + THICKNESS[idx] <= TRUCK_THICKNESS_CAP
                    and w + WEIGHT[idx] <= TRUCK_WEIGHT_CAP
                    and (not SPECIAL[idx] or s + THICKNESS[idx] <= SPECIAL_THICKNESS_CAP)
                ):
                    state[truck][idx] += 1
                    break
    greedy_a = tuple(state[0])
    greedy_b = tuple(state[1])
    best = _make_solution(greedy_a, greedy_b)

    suffix_thickness = [0] * (len(order) + 1)
    for pos in range(len(order) - 1, -1, -1):
        i = order[pos]
        suffix_thickness[pos] = suffix_thickness[pos + 1] + QUANTITY[i] * THICKNESS[i]

    nodes = 0

    def dfs(
        pos: int,
        a: list[int],
        b: list[int],
        ta: int,
        tb: int,
        wa: int,
        wb: int,
        sa: int,
        sb: int,
    ) -> None:
        nonlocal best, nodes
        nodes += 1
        if best is not None and ta + tb + suffix_thickness[pos] <= best.total_thickness:
            return
        if pos == len(order):
            candidate = _make_solution(tuple(a), tuple(b))
            if best is None or candidate.total_thickness > best.total_thickness:
                best = candidate
            return

        i = order[pos]
        max_count = ordered_remaining[pos]
        # Try larger allocations first to find strong incumbents early.
        for count_a in range(max_count, -1, -1):
            nta = ta + count_a * ordered_thickness[pos]
            nwa = wa + count_a * ordered_weight[pos]
            nsa = sa + count_a * ordered_thickness[pos] if ordered_special[pos] else sa
            if nta > TRUCK_THICKNESS_CAP or nwa > TRUCK_WEIGHT_CAP or nsa > SPECIAL_THICKNESS_CAP:
                continue
            for count_b in range(max_count - count_a, -1, -1):
                ntb = tb + count_b * ordered_thickness[pos]
                nwb = wb + count_b * ordered_weight[pos]
                nsb = sb + count_b * ordered_thickness[pos] if ordered_special[pos] else sb
                if ntb > TRUCK_THICKNESS_CAP or nwb > TRUCK_WEIGHT_CAP or nsb > SPECIAL_THICKNESS_CAP:
                    continue
                a[i] = count_a
                b[i] = count_b
                dfs(pos + 1, a, b, nta, ntb, nwa, nwb, nsa, nsb)
                a[i] = 0
                b[i] = 0

    dfs(0, [0] * 7, [0] * 7, 0, 0, 0, 0, 0, 0)
    assert best is not None
    best.nodes = nodes  # type: ignore[attr-defined]
    return best


def _make_solution(a: tuple[int, ...], b: tuple[int, ...]) -> Solution:
    ta = sum(x * y for x, y in zip(a, THICKNESS))
    tb = sum(x * y for x, y in zip(b, THICKNESS))
    wa = sum(x * y for x, y in zip(a, WEIGHT))
    wb = sum(x * y for x, y in zip(b, WEIGHT))
    sa = sum(a[i] * THICKNESS[i] for i in range(4, 7))
    sb = sum(b[i] * THICKNESS[i] for i in range(4, 7))
    return Solution(ta + tb, a, b, wa + wb, ta, tb, wa, wb, sa, sb)


def main() -> None:
    result = solve()
    labels = [f"C{i}" for i in range(1, 8)]
    print("Problem 1: two flatbed trucks")
    print(f"Maximum total thickness: {result.total_thickness / 10:.1f} cm")
    print(f"Total unused space: {(20400 - result.total_thickness) / 10:.1f} cm")
    print(f"Total loaded weight: {result.total_weight / 1000:.1f} t")
    print()
    for name, counts, thickness, weight, special in (
        ("Truck A", result.truck_a, result.truck_a_thickness, result.truck_a_weight, result.truck_a_special),
        ("Truck B", result.truck_b, result.truck_b_thickness, result.truck_b_weight, result.truck_b_special),
    ):
        print(name)
        print("  counts:", dict(zip(labels, counts)))
        print(f"  thickness: {thickness / 10:.1f} / 1020.0 cm")
        print(f"  weight: {weight / 1000:.1f} / 40.0 t")
        print(f"  C5-C7 thickness: {special / 10:.1f} / 302.7 cm")
    if result.total_thickness == 2 * TRUCK_THICKNESS_CAP:
        print("\nOptimality certificate: both trucks attain their thickness capacity.")
    else:
        print(f"\nSearch nodes: {getattr(result, 'nodes', 'n/a')}")


if __name__ == "__main__":
    main()
