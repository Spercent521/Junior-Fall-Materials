"""Exact enumeration for the alternative fleet-wide special thickness limit."""
from itertools import product

from solve_problem1 import THICKNESS, WEIGHT, QUANTITY, _make_solution


def solve():
    special = [
        x for x in product(*(range(q + 1) for q in QUANTITY[4:]))
        if sum(a * b for a, b in zip(x, THICKNESS[4:])) <= 3027
    ]
    candidates = []
    for ordinary in product(*(range(q + 1) for q in QUANTITY[:4])):
        for tail in special:
            counts = ordinary + tail
            thickness = sum(a * b for a, b in zip(counts, THICKNESS))
            weight = sum(a * b for a, b in zip(counts, WEIGHT))
            if thickness <= 20400 and weight <= 80000:
                candidates.append((thickness, counts))
    candidates.sort(reverse=True)
    for thickness, counts in candidates:
        for a in product(*(range(q + 1) for q in counts)):
            ta = sum(x * t for x, t in zip(a, THICKNESS))
            if not thickness - 10200 <= ta <= 10200:
                continue
            b = tuple(q - x for q, x in zip(counts, a))
            wa = sum(x * w for x, w in zip(a, WEIGHT))
            wb = sum(x * w for x, w in zip(b, WEIGHT))
            if wa <= 40000 and wb <= 40000:
                return _make_solution(a, b)
    raise RuntimeError("No feasible allocation")


if __name__ == "__main__":
    r = solve()
    print("Alternative: C5-C7 thickness limited to 302.7 cm across both trucks")
    print(f"Maximum thickness: {r.total_thickness / 10:.1f} cm")
    print(f"Unused space: {(20400 - r.total_thickness) / 10:.1f} cm")
    print("Truck A:", r.truck_a)
    print("Truck B:", r.truck_b)
    print(f"Truck thicknesses: {r.truck_a_thickness / 10}, {r.truck_b_thickness / 10} cm")
    print(f"Truck weights: {r.truck_a_weight}, {r.truck_b_weight} kg")
    print(f"Combined special thickness: {(r.truck_a_special + r.truck_b_special) / 10:.1f} cm")
