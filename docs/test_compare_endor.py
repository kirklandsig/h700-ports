import unittest

from compare_endor import collect, shared


class EndorTests(unittest.TestCase):
    def test_shared_load(self):
        def frame(ms, draws):
            return ms * 1_000_000, draws, 20_000_000, 18_000_000, 1_000_000

        runs = {
            "a": [frame(20, 8000), frame(40, 8099), frame(40, 8100), frame(90, 8200)],
            "b": [frame(30, 8000), frame(35, 8101), frame(45, 8199)],
        }
        a, b = shared(runs).values()
        self.assertEqual((a["frames"], b["frames"]), (4, 3))
        for result in (a, b):
            self.assertEqual((result["bins"], result["weight"]), (2, 2))
            self.assertEqual(result["ms"], 35)
            self.assertEqual(result["cpu_ms"], 20)
        self.assertEqual(a["late_pct"], 75)
        self.assertEqual(b["late_pct"], 50)

    def test_optional_stage_times(self):
        groups = {("a", "flight"): [[0, 25, 65, 100]]}
        rows = [
            ["a", 1, 1, 8000, 25, 20, 15, 1, 2, 6, 3],
            ["a", 1, 2, 8099, 40, 21, 16, 3, 0, 10, 5],
            ["a", 1, 3, 8100, 35, 22, 10, 8, 3, 12, 6],
        ]
        a = collect(groups, rows, ["a"], stages=True)["a"]
        self.assertEqual(a[0], (25, 8000, 20, 15, 2, 1, 6, 3))
        samples = {"a": a, "b": [a[0], a[2]]}
        result = shared(samples, stages=True)["a"]
        self.assertEqual(result["weight"], 2)
        self.assertAlmostEqual(result["gx_wait_ms"] * 1e6, 5)
        self.assertAlmostEqual(result["submit_wall_ms"] * 1e6, 10)
        self.assertAlmostEqual(result["submit_cpu_ms"] * 1e6, 5)
        plain = shared({k: [r[:5] for r in v] for k, v in samples.items()})["a"]
        self.assertEqual({k: result[k] for k in plain}, plain)
        self.assertNotIn("gx_wait_ms", plain)

    def test_reject_mixed_stage_fields(self):
        full = (25, 8000, 20, 15, 2, 1, 6, 3)
        for stages in (True, False):
            with self.assertRaises(ValueError):
                shared({"a": [full], "b": [full[:5]]}, stages=stages)

    def test_deadline(self):
        result = shared({"a": [(33333333, 8000, 0, 0, 0)], "b": [(33333334, 8000, 0, 0, 0)]})
        self.assertEqual(result["a"]["late_pct"], 0)
        self.assertEqual(result["b"]["late_pct"], 100)

    def test_no_shared_load(self):
        with self.assertRaises(ValueError):
            shared({"a": [(50, 8000, 0, 0, 0)], "b": [(50, 8100, 0, 0, 0)]})
        with self.assertRaises(ValueError):
            shared({"only": []})

    def test_segments_and_order(self):
        groups = {("demo", "flight"): [[0, 25, 65], [0, 30]]}
        rows = [["demo", s, i, d, 25, 20, 15, 0, 0, 0, 0]
                for s, i, d in [(1, 1, 7999), (1, 2, 8000), (2, 1, 8100)]]
        result = collect(groups, rows, ["demo"])
        self.assertEqual(result["demo"], [(40, 8000, 20, 15, 0), (30, 8100, 20, 15, 0)])
        for bad in (rows[:-1], rows[1:], rows + rows[:1], rows[::-1]):
            with self.assertRaises(ValueError):
                collect(groups, bad, ["demo"])


if __name__ == "__main__":
    unittest.main()
