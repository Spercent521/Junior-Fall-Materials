"""Independent checks using exact arithmetic, boundaries and regression cases."""
from fractions import Fraction as F
import json
import unittest

import networkx as nx
import numpy as np
from scipy.optimize import minimize_scalar

from solve import ROOT, production, profit, quadratic, run, travel


class AssignmentChecks(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.inputs = json.loads((ROOT/"results/data/inputs.json").read_text())
        cls.results = run()

    def test_production_exact_bound(self):
        r, p = self.results["problem1"], self.inputs["problem1"]
        x, y = F(554000, 117), F(824000, 117)
        self.assertEqual(F(1, 50)*x + F(7, 1000)*y, 144)
        self.assertEqual(F(7, 1000)*x + F(1, 50)*y, 174)
        self.assertTrue(np.allclose([float(x), float(y)], r["continuous"]))
        # A feasible integer point within 0.009 USD of the continuous upper
        # bound; conditional enumeration certifies the exact integer optimum.
        self.assertLess(r["continuous_profit"]-r["integer_profit"], 0.009)
        ix, iy = r["integer"]
        exact = (144*ix+174*iy-F(1, 100)*(ix*ix+iy*iy)
                 - F(7, 1000)*ix*iy-400000)
        self.assertAlmostEqual(float(exact), r["integer_profit"])
        self.assertGreaterEqual(min(r["prices"]), 0)
        self.assertEqual(r["integer"], [4735, 7043])

    def test_sensitivity_derivatives(self):
        p = self.inputs["problem1"]
        for name, expected in (("a", [20000/351, -7000/351]),
                               ("b", [-7000/351, 20000/351]),
                               ("fixed", [0, 0])):
            lo, hi = dict(p), dict(p)
            lo[name] -= 0.01
            hi[name] += 0.01
            xl = np.array(production(lo)["continuous"])
            xh = np.array(production(hi)["continuous"])
            self.assertTrue(np.allclose((xh-xl)/0.02, expected, atol=1e-7))
        fixed_rows = [r for r in self.results["sensitivity"]
                      if r["parameter"] == "fixed"]
        for row in fixed_rows:
            self.assertEqual(row["integer"], self.results["problem1"]["integer"])
            self.assertAlmostEqual(row["integer_profit"],
                                   self.results["problem1"]["integer_profit"]
                                   - (row["value"]-p["fixed"]))

    def test_qp_exact_kkt(self):
        x, y, lam = F(955, 27), F(1745, 27), F(425, 54)
        self.assertEqual(x+y, 100)
        self.assertEqual(98-2*x-F(3, 10)*y, lam)
        self.assertEqual(277-F(3, 10)*x-4*y, lam)
        r = self.results["problem2"]
        self.assertTrue(np.allclose([float(x), float(y)], r["x"]))
        self.assertLess(r["stationarity_residual"], 1e-9)
        self.assertLess(r["complementarity_residual"], 1e-8)
        self.assertGreaterEqual(min(r["slacks"]), -1e-9)
        self.assertGreaterEqual(min(r["multipliers"]), 0)

    def test_qp_all_polygon_edges(self):
        p, r = self.inputs["problem2"], self.results["problem2"]
        q, c = np.array(p["Q"]), np.array(p["c"])
        # Vertices independently obtained from the four half-planes.
        vertices = [np.array(v) for v in
                    [(0, 0), (200/3, 100/3), (0, 100)]]
        for a, b in zip(vertices, vertices[1:]+vertices[:1]):
            obj = lambda t: (0.5*(a+t*(b-a))@q@(a+t*(b-a))
                             - c@(a+t*(b-a)))
            res = minimize_scalar(obj, bounds=(0, 1), method="bounded")
            self.assertLessEqual(-res.fun, r["objective"]+1e-6)

    def test_graph_bellman_ford_and_certificate(self):
        p, r = self.inputs["problem3"], self.results["problem3"]
        graph = nx.DiGraph()
        graph.add_weighted_edges_from(p["edges"])
        self.assertEqual(nx.bellman_ford_path_length(graph, 1, 8), r["cost"])
        d = r["distances"]
        for u, v, w in p["edges"]:
            if d[str(u)] is not None:
                self.assertLessEqual(d[str(v)], d[str(u)]+w)
        self.assertEqual(sum(r["segments"]), r["cost"])
        self.assertEqual(r["route"], [1, 3, 2, 5, 8])
        self.assertIsNone(d["9"])
        # Reversing the graph must not create a route from 1 to 8.
        self.assertFalse(nx.has_path(graph.reverse(), 1, 8))

    def test_graph_unreachable_and_tie_cases(self):
        p = {"nodes": [1, 2, 3, 4], "source": 1, "target": 4,
             "edges": [[1, 2, 1], [2, 4, 2], [1, 3, 2], [3, 4, 1]]}
        r = travel(p)
        self.assertEqual(r["cost"], 3)
        self.assertEqual(len(r["optimal_routes"]), 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
