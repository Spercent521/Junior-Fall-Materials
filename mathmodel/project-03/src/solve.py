"""Solve all three assignment problems. Run from any working directory."""
import argparse
import itertools
import json
from pathlib import Path

import networkx as nx
import numpy as np
from scipy.optimize import minimize

ROOT = Path(__file__).resolve().parents[1]


def profit(p, x):
    x1, x2 = x
    return ((p["a"] - p["c1"]) * x1 + (p["b"] - p["c2"]) * x2
            - p["s1"] * x1**2 - p["s2"] * x2**2
            - (p["t12"] + p["t21"]) * x1 * x2 - p["fixed"])


def production(p):
    q = np.array([[2*p["s1"], p["t12"] + p["t21"]],
                  [p["t12"] + p["t21"], 2*p["s2"]]])
    c = np.array([p["a"] - p["c1"], p["b"] - p["c2"]])
    if np.linalg.eigvalsh(q).min() <= 0:
        raise ValueError("The production objective must be strictly concave.")
    prices = lambda x: np.array([
        p["a"] - p["s1"]*x[0] - p["t12"]*x[1],
        p["b"] - p["t21"]*x[0] - p["s2"]*x[1]])
    x = np.linalg.solve(q, c)
    # For the supplied parameter range the stationary point is feasible.
    if min(x) < 0 or min(prices(x)) < 0:
        raise ValueError("Stationary point outside the declared model domain.")
    # Exact one-dimensional enumeration: optimize the second coordinate
    # conditionally for every feasible integer first coordinate.
    best = (-float("inf"), None)
    for i in range(int(p["a"]/p["s1"]) + 1):
        upper = min((p["a"] - p["s1"]*i)/p["t12"],
                    (p["b"] - p["t21"]*i)/p["s2"])
        limit = int(np.floor(upper + 1e-9))
        if limit < 0:
            continue
        y = (c[1] - (p["t12"] + p["t21"])*i)/(2*p["s2"])
        for j in {max(0, min(limit, int(np.floor(y)))),
                  max(0, min(limit, int(np.ceil(y))))}:
            value = profit(p, (i, j))
            if value > best[0]:
                best = (value, [i, j])
    return {"continuous": x.tolist(), "continuous_profit": profit(p, x),
            "integer": best[1], "integer_profit": best[0],
            "prices": prices(best[1]).tolist(),
            "curvature_eigenvalues": np.linalg.eigvalsh(q).tolist(),
            "enumerated_x1": int(p["a"]/p["s1"]) + 1}


def sensitivity(p):
    baseline = production(p)
    q = np.array([[2*p["s1"], p["t12"] + p["t21"]],
                  [p["t12"] + p["t21"], 2*p["s2"]]])
    rows = []
    for name in ("a", "b", "fixed"):
        direction = {"a": [1, 0], "b": [0, 1], "fixed": [0, 0]}[name]
        derivative = np.linalg.solve(q, direction)
        dv = {"a": baseline["continuous"][0],
              "b": baseline["continuous"][1], "fixed": -1}[name]
        for change in (-0.1, 0.1):
            altered = dict(p)
            altered[name] *= 1 + change
            result = production(altered)
            rows.append({"parameter": name, "change": change,
                         "value": altered[name], **result})
        rows[-1]["local_derivative_x"] = derivative.tolist()
        rows[-1]["local_derivative_profit"] = dv
        rows[-1]["elasticity_x"] = (
            p[name] * derivative / np.array(baseline["continuous"])).tolist()
        rows[-1]["elasticity_profit"] = (
            p[name] * dv / baseline["continuous_profit"])
    return rows


def quadratic(p):
    q, c, a, b = (np.array(p[k], dtype=float) for k in ("Q", "c", "A", "b"))
    accepted = []
    for size in range(3):
        for active in itertools.combinations(range(len(b)), size):
            aa = a[list(active)]
            matrix = np.block([[q, aa.T], [aa, np.zeros((size, size))]])
            try:
                z = np.linalg.solve(matrix, np.r_[c, b[list(active)]])
            except np.linalg.LinAlgError:
                continue
            x, multipliers = z[:2], np.zeros(len(b))
            multipliers[list(active)] = z[2:]
            if np.max(a@x-b) <= 1e-8 and min(multipliers) >= -1e-8:
                accepted.append((x, multipliers, active))
    if len(accepted) != 1:
        raise ValueError("Expected one unique KKT solution.")
    x, multipliers, active = accepted[0]
    objective = lambda y: 0.5*y@q@y-c@y
    independent = minimize(objective, [30., 60.], jac=lambda y: q@y-c,
                           constraints={"type": "ineq", "fun": lambda y: b-a@y,
                                        "jac": lambda y: -a},
                           method="SLSQP", options={"ftol": 1e-8})
    if not independent.success or np.max(abs(x-independent.x)) > 1e-5:
        raise AssertionError(independent.message)
    return {"x": x.tolist(), "objective": -objective(x),
            "multipliers": multipliers.tolist(), "slacks": (b-a@x).tolist(),
            "stationarity_residual": float(np.max(abs(q@x-c+a.T@multipliers))),
            "complementarity_residual": float(np.max(abs(multipliers*(b-a@x)))),
            "active": list(active), "slsqp_x": independent.x.tolist(),
            "curvature_eigenvalues": np.linalg.eigvalsh(q).tolist()}


def travel(p):
    graph = nx.DiGraph()
    graph.add_nodes_from(p["nodes"])
    graph.add_weighted_edges_from(p["edges"])
    cost, route = nx.single_source_dijkstra(graph, p["source"], p["target"])
    paths = list(nx.all_simple_paths(graph, p["source"], p["target"]))
    values = [nx.path_weight(graph, path, "weight") for path in paths]
    if cost != min(values):
        raise AssertionError("Dijkstra and enumeration disagree.")
    distances = nx.single_source_dijkstra_path_length(graph, p["source"])
    return {"route": route, "cost": cost, "simple_path_count": len(paths),
            "optimal_routes": [path for path, value in zip(paths, values)
                               if value == cost],
            "distances": {str(k): distances.get(k) for k in p["nodes"]},
            "segments": [graph[u][v]["weight"] for u, v in zip(route, route[1:])]}


def run():
    inputs = json.loads((ROOT/"results/data/inputs.json").read_text())
    return {"problem1": production(inputs["problem1"]),
            "sensitivity": sensitivity(inputs["problem1"]),
            "problem2": quadratic(inputs["problem2"]),
            "problem3": travel(inputs["problem3"])}


def display(results, part):
    if part in ("all", "1"):
        r = results["problem1"]
        print("PROBLEM 1 | television production")
        print("Continuous x:", ", ".join(f"{v:.6f}" for v in r["continuous"]))
        print("Integer x:", r["integer"])
        print(f"Annual profit: USD {r['integer_profit']:.3f}")
        print("Prices: USD", ", ".join(f"{v:.3f}" for v in r["prices"]))
        print("Integer global check:", r["enumerated_x1"], "x1 values")
        print("Sensitivity: one parameter at a time; integer re-optimization")
        for row in results["sensitivity"]:
            print(f"  {row['parameter']:5s} {row['change']:+.0%}: "
                  f"x={row['integer']}, profit={row['integer_profit']:.3f}")
    if part in ("all", "2"):
        r = results["problem2"]
        print("PROBLEM 2 | KKT quadratic programming")
        print("x:", ", ".join(f"{v:.9f}" for v in r["x"]))
        print(f"Maximum: {r['objective']:.9f}")
        print("Multipliers:", ", ".join(f"{v:.9f}" for v in r["multipliers"]))
        print("Slacks:", ", ".join(f"{v:.9f}" for v in r["slacks"]))
        print(f"Stationarity residual: {r['stationarity_residual']:.3e}")
        print(f"Complementarity residual: {r['complementarity_residual']:.3e}")
        print("Independent SLSQP comparison: PASS")
    if part in ("all", "3"):
        r = results["problem3"]
        print("PROBLEM 3 | directed shortest path")
        print("Route:", " -> ".join(f"v{v}" for v in r["route"]))
        print("Segment costs:", r["segments"])
        print("Minimum cost:", r["cost"])
        print("Distances v1..v9:", list(r["distances"].values()))
        print("All simple paths checked:", r["simple_path_count"])
        print("All optimal routes:", r["optimal_routes"])
        print("Dijkstra / independent enumeration: PASS")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--part", choices=("all", "1", "2", "3"), default="all")
    args = parser.parse_args()
    results = run()
    (ROOT/"results/data/solutions.json").write_text(
        json.dumps(results, ensure_ascii=False, indent=2) + "\n")
    display(results, args.part)
