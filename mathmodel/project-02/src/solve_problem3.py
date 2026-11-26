from __future__ import annotations

import numpy as np


DIST = np.array(
    [
        [0, 7, 4, 5, 8, 6, 12, 13, 11, 18],
        [7, 0, 3, 10, 9, 14, 5, 14, 17, 17],
        [4, 3, 0, 5, 9, 10, 21, 8, 27, 12],
        [5, 10, 5, 0, 14, 9, 10, 9, 23, 16],
        [8, 9, 9, 14, 0, 7, 8, 7, 20, 19],
        [6, 14, 10, 9, 7, 0, 13, 5, 25, 13],
        [12, 5, 21, 10, 8, 13, 0, 23, 21, 18],
        [13, 14, 8, 9, 7, 5, 23, 0, 18, 12],
        [11, 17, 27, 23, 20, 25, 21, 18, 0, 16],
        [18, 17, 12, 16, 19, 13, 18, 12, 16, 0],
    ],
    dtype=int,
)


def solve() -> tuple[int, list[int]]:
    n = len(DIST)
    start = 0
    full = (1 << n) - 1
    dp = {}
    parent = {}
    dp[(1 << start, start)] = 0

    for size in range(1, n + 1):
        for mask in range(1 << n):
            if not (mask & (1 << start)) or mask.bit_count() != size:
                continue
            for last in range(n):
                state = (mask, last)
                if state not in dp:
                    continue
                current = dp[state]
                for nxt in range(1, n):
                    if mask & (1 << nxt):
                        continue
                    new_state = (mask | (1 << nxt), nxt)
                    candidate = current + int(DIST[last, nxt])
                    if candidate < dp.get(new_state, 10**9):
                        dp[new_state] = candidate
                        parent[new_state] = state

    best_length = 10**9
    best_last = None
    for last in range(1, n):
        candidate = dp[(full, last)] + int(DIST[last, start])
        if candidate < best_length:
            best_length = candidate
            best_last = last

    assert best_last is not None
    route_reversed = [best_last]
    state = (full, best_last)
    while state != (1 << start, start):
        state = parent[state]
        route_reversed.append(state[1])
    route = list(reversed(route_reversed))
    route.append(start)
    return best_length, [x + 1 for x in route]


def main() -> None:
    length, route = solve()
    print("Problem 3: travelling salesman problem")
    print(f"Shortest closed-tour length: {length}")
    print("Optimal route:", " -> ".join(map(str, route)))


if __name__ == "__main__":
    main()
