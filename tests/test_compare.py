import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"scripts"))
from compare_reports import comparison,mean
class Compare(unittest.TestCase):
    def test_ratio_and_missing(self):
        a={"logical_cpu_count":12,"metrics":{"cpu_pct_total":{"mean":2,"samples":3}}}
        b={"logical_cpu_count":12,"metrics":{"cpu_pct_total":{"mean":3,"samples":3}}}
        self.assertIn("1.50x",comparison(a,b))
        self.assertIn("N/A",comparison(a,b))
    def test_zero(self):
        a={"logical_cpu_count":12,"metrics":{"cpu_pct_total":{"mean":0,"samples":3}}}
        b={"logical_cpu_count":12,"metrics":{"cpu_pct_total":{"mean":3,"samples":3}}}
        self.assertIn("0.00 | 3.00 | N/A",comparison(a,b))
    def test_invalid(self):
        with self.assertRaises(ValueError):
            mean({"metrics":{"cpu_pct_total":{"mean":-1,"samples":1}}},"cpu_pct_total")
        with self.assertRaises(ValueError):
            comparison({"logical_cpu_count":12},{"logical_cpu_count":8})
if __name__ == "__main__":
    unittest.main()
