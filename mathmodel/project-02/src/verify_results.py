"""Check constraints and independently enumerate all TSP tours."""
from itertools import permutations

from check_global_limit import solve as solve_global
from solve_problem1 import QUANTITY, solve as solve1
from solve_problem2 import SCORES, solve as solve2
from solve_problem3 import DIST, solve as solve3


def main():
    for global_limit, r in ((False, solve1()), (True, solve_global())):
        assert all(a+b <= q for a,b,q in zip(r.truck_a,r.truck_b,QUANTITY))
        assert max(r.truck_a_thickness,r.truck_b_thickness) <= 10200
        assert max(r.truck_a_weight,r.truck_b_weight) <= 40000
        if global_limit:
            assert r.truck_a_special+r.truck_b_special <= 3027
            assert r.total_thickness == 20394
        else:
            assert max(r.truck_a_special,r.truck_b_special) <= 3027
            assert r.total_thickness == 20400
    r = solve2()
    all_round = set(r["all_round_players"])
    singles = set(r["single_players"])
    assert len(all_round)==3 and len(singles)==11
    assert all_round.isdisjoint(singles)
    assert all_round | singles == set(range(1,15))
    counts = [0]*5
    scaled_score = sum(int(SCORES[:,i-1].sum())*4 for i in all_round)
    for person, events in r["single_players"].items():
        assert 1<=len(events)<=3 and len(set(events))==len(events)
        for event in events:
            counts[event-1]+=1
            scaled_score += int(SCORES[event-1,person-1])*5
    assert max(counts)<=6 and counts==r["event_counts"]
    assert scaled_score == 1549 and r["max_score"]==scaled_score/5
    length, route = solve3()
    assert route[0]==route[-1]==1
    assert sorted(route[:-1])==list(range(1,11))
    assert sum(int(DIST[a-1,b-1]) for a,b in zip(route,route[1:]))==length
    distances = DIST.tolist()
    brute_min = min(
        distances[0][p[0]] + sum(distances[a][b] for a,b in zip(p,p[1:])) + distances[p[-1]][0]
        for p in permutations(range(1,10))
    )
    assert brute_min==length==77
    print("All allocation constraints and exact score checks passed.")
    print("TSP independently checked against all 362880 tours: minimum = 77.")


if __name__ == "__main__":
    main()
