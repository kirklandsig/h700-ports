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
