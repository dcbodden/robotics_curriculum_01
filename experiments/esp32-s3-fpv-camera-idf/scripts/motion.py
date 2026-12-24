"""Measure a 60-second filmed viewer interval from manually reviewed timer readings."""
import argparse
import csv
from fractions import Fraction
import json
from pathlib import Path
from statistics import median


def measure(rows, rate):
    rate = Fraction(rate)
    if rate <= 0:
        raise ValueError("Recording rate must be positive")
    end = 60 * rate
    last_frame = -1
    last_display = last_source = -1
    changes = []
    delays = []
    for row in rows:
        frame = int(row["frame"])
        display = int(row["display_ms"])
        if frame <= last_frame or display < last_display or display < 0:
            raise ValueError("Use increasing frame indices and an uninterrupted timer")
        if frame < end:
            if display != last_display:
                changes.append(frame)
            if row["source_ms"].strip():
                source = int(row["source_ms"])
                if source < display or source < last_source:
                    raise ValueError("Check source and displayed readings")
                delays.append(source - display)
                last_source = source
        last_frame, last_display = frame, display
    if not changes or changes[0] != 0 or last_frame < end:
        raise ValueError("Include first motion at frame zero and an observation at or after 60 s")
    gaps = [b - a for a, b in zip(changes, changes[1:] + [end])]
    return dict(updates=len(changes), displayed_fps=len(changes)/60,
                longest_unchanged_ms=float(max(gaps)*1000/rate),
                recording_frame_ms=float(1000/rate), delay_samples=len(delays),
                median_delay_ms=median(delays) if delays else None,
                worst_delay_ms=max(delays, default=None))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", type=Path)
    parser.add_argument("--rate", required=True, type=Fraction, help="Recording FPS, e.g. 60 or 60000/1001")
    args = parser.parse_args()
    try:
        with args.csv.open(newline="") as f:
            print(json.dumps(measure(csv.DictReader(f), args.rate), indent=2))
    except (ValueError, TypeError, KeyError, AttributeError) as exc:
        parser.error(f"Check frame,display_ms,source_ms columns and timing. {exc}")
