import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"scripts"))
from compare_reports import comparison,mean


def fixture(source, value):
    return dict(source=source, completed=True, logical_cpu_count=12, elapsed_s=3.01,
                duration_requested_s=3, hardware_decode_requested=True,
                metrics={"cpu_pct_total": dict(mean=value, p95=value, max=value, samples=3)})


class Compare(unittest.TestCase):
    def setUp(self):
        self.a = fixture("replay", 2)
        self.b = fixture("usb", 3)

    def test_ratio_and_missing(self):
        self.assertIn("1.50x", comparison(self.a, self.b))
        self.b["metrics"]["cpu_pct_total"]["samples"] = 2
        table = comparison(self.a, self.b)
        self.assertIn("n=3/2", table)
        self.assertNotIn("1.50x", table)
        self.assertIn("N/A | N/A | N/A", table)

    def test_zero(self):
        self.assertIn("0.00 | 3.00 | N/A", comparison(fixture("replay", 0), self.b))

    def test_invalid(self):
        for value in (-1, 101, True, float("nan"), float("inf")):
            with self.assertRaises(ValueError):
                mean(fixture("usb", value), "cpu_pct_total")
        for n in (0, True, 1.5, 4):
            self.b["metrics"]["cpu_pct_total"]["samples"] = n
            with self.assertRaises(ValueError):
                comparison(self.a, self.b)

    def test_mismatch(self):
        for key, value in dict(source="replay", elapsed_s=2, completed="false",
                               duration_requested_s=4, hardware_decode_requested=False,
                               logical_cpu_count=8).items():
            with self.assertRaises(ValueError):
                comparison(self.a, {**self.b, key: value})
