import csv
from fractions import Fraction
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from motion import measure


def readings(*lines):
    return csv.DictReader(["frame,display_ms,source_ms", *lines])


class MotionTest(unittest.TestCase):
    def test_ten_fps(self):
        # A 60 Hz film with six identical observations per displayed update.
        rows = (dict(frame=i, display_ms=100*(i//6), source_ms="") for i in range(3601))
        r = measure(rows, 60)
        self.assertEqual((r["updates"], r["displayed_fps"], r["longest_unchanged_ms"]), (600, 10, 100))
        self.assertIsNone(r["median_delay_ms"])
        self.assertIsNone(r["worst_delay_ms"])

    def test_delay_and_freeze(self):
        rows = readings("0,1000,1100", "6,1100,", "12,1100,1300", "60,2000,2300",
                        "3600,61000,61999")
        r = measure(rows, 60)
        self.assertEqual((r["updates"], r["displayed_fps"]), (3, .05))
        self.assertEqual(r["longest_unchanged_ms"], 59000)
        self.assertEqual((r["delay_samples"], r["median_delay_ms"], r["worst_delay_ms"]), (3, 200, 300))

    def test_fractional_and_boundary(self):
        r = measure(readings("0,300,410", "60,1300,1430", "3597,60200,"), Fraction(60000, 1001))
        self.assertEqual(r["median_delay_ms"], 120)
        self.assertAlmostEqual(r["longest_unchanged_ms"], 58999)
        rows = [dict(frame=i, display_ms=i, source_ms="") for i in range(0, 3601, 4)
                if not 0 < i < 60]
        r = measure(rows, 60)
        self.assertEqual(r["longest_unchanged_ms"], 1000)
        self.assertGreater(r["displayed_fps"], 10)

    def test_invalid_or_partial(self):
        for sample in [(), ("0,100,",), ("1,100,", "3600,200,"),
                       ("0,100,99", "3600,100,"), ("0,100,", "3600,99,"),
                       ("0,100,", "0,110,", "3600,120,")]:
            with self.assertRaises(ValueError):
                measure(readings(*sample), 60)


if __name__ == "__main__":
    unittest.main()
