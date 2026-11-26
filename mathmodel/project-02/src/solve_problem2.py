from __future__ import annotations

from pathlib import Path

import numpy as np


SCORES = np.array(
    [
        [10, 1, 4, 10, 5, 5, 4, 6, 2, 4, 8, 6, 10, 9],
        [9, 5, 6, 4, 4, 7, 4, 7, 8, 6, 7, 8, 1, 4],
        [7, 5, 5, 6, 7, 7, 8, 8, 7, 10, 2, 6, 4, 5],
        [3, 5, 9, 5, 8, 6, 9, 10, 6, 6, 5, 4, 2, 4],
        [3, 10, 8, 2, 8, 7, 7, 5, 8, 6, 9, 8, 3, 7],
    ],
    dtype=int,
)


def subsets() -> list[tuple[int, ...]]:
    result = []
    for mask in range(1, 1 << 5):
        if mask.bit_count() <= 3:
            result.append(tuple(i for i in range(5) if mask & (1 << i)))
    return result


OPTIONS = subsets()
OPTION_MASKS = [sum(1 << j for j in opt) for opt in OPTIONS]
OPTION_VALUES = np.array([SCORES[list(opt), :].sum(axis=0) for opt in OPTIONS], dtype=int)


def solve() -> dict:
    # DP state: (number of all-around players, five event counts) -> maximum score.
    # The parent map stores enough information to reconstruct the assignment.
    shape = (4, 7, 7, 7, 7, 7)
    dp = np.full(shape, -10**9, dtype=int)
    dp[(0, 0, 0, 0, 0, 0)] = 0
    parents: list[dict[tuple[int, ...], tuple[tuple[int, ...], str, int | tuple[int, ...]]]] = [
        {} for _ in range(15)
    ]

    for person in range(14):
        next_dp = np.full(shape, -10**9, dtype=int)
        next_parents: dict[tuple[int, ...], tuple[tuple[int, ...], str, int | tuple[int, ...]]] = {}
        for state in np.ndindex(shape):
            current = int(dp[state])
            if current < 0:
                continue
            all_round, *counts = state
            if all_round < 3:
                new_state = (all_round + 1, *counts)
                value = current + int(SCORES[:, person].sum()) * 4
                if value > next_dp[new_state]:
                    next_dp[new_state] = value
                    next_parents[new_state] = (state, "all_round", ())
            for option_id, mask in enumerate(OPTION_MASKS):
                new_counts = counts.copy()
                for event in range(5):
                    if mask & (1 << event):
                        new_counts[event] += 1
                if max(new_counts) > 6:
                    continue
                new_state = (all_round, *new_counts)
                value = current + int(OPTION_VALUES[option_id, person]) * 5
                if value > next_dp[new_state]:
                    next_dp[new_state] = value
                    next_parents[new_state] = (state, "single", option_id)
        dp = next_dp
        parents[person + 1] = next_parents

    final_state = max(
        (state for state in np.ndindex(shape) if state[0] == 3),
        key=lambda state: int(dp[state]),
    )
    assignment = [None] * 14
    state = final_state
    for person in range(14, 0, -1):
        previous, kind, detail = parents[person][state]
        assignment[person - 1] = (kind, detail)
        state = previous

    all_round_players = [i + 1 for i, (kind, _) in enumerate(assignment) if kind == "all_round"]
    single_players: dict[int, tuple[int, ...]] = {}
    event_counts = [0] * 5
    for i, (kind, detail) in enumerate(assignment):
        if kind == "single":
            opt = OPTIONS[int(detail)]
            single_players[i + 1] = tuple(e + 1 for e in opt)
            for e in opt:
                event_counts[e] += 1

    all_round_score = sum(int(SCORES[:, i].sum()) * 4 for i in range(14) if i + 1 in all_round_players) / 5
    single_score = sum(
        int(SCORES[np.array([e - 1 for e in events]), player - 1].sum())
        for player, events in single_players.items()
    )
    return {
        "max_score": int(dp[final_state]) / 5,
        "all_round_players": all_round_players,
        "single_players": single_players,
        "event_counts": event_counts,
        "all_round_score": all_round_score,
        "single_score": single_score,
    }


def main() -> None:
    result = solve()
    print("Problem 2: workshop competition")
    print(f"Maximum workshop score: {result['max_score']}")
    print(f"All-round players: {result['all_round_players']}")
    print(f"All-round contribution: {result['all_round_score']}")
    print("Single-event assignments:")
    for player, events in result["single_players"].items():
        print(f"  Player {player}: events {events}")
    print(f"Single-event contribution: {result['single_score']}")
    print(f"Event participation counts: {result['event_counts']}")


if __name__ == "__main__":
    main()
