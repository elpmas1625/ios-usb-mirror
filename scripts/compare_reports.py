"""Compare two actual benchmark JSONs. No invented numbers; unavailable values stay N/A."""
import argparse
import json
import math
from pathlib import Path

METRICS = {
    "cpu_pct_total": "CPU (% of total logical CPU)",
    "gpu_3d_pct_max_engine": "GPU 3D (% busiest engine)",
    "gpu_video_decode_pct_max_engine": "GPU Video Decode (% busiest engine)",
    "working_set_mib_sum": "RAM working set (MiB, summed)",
    "private_commit_mib_sum": "Private commit (MiB)",
    "gpu_dedicated_mib_sum": "Dedicated GPU memory (MiB)",
    "gpu_shared_mib_sum": "Shared GPU memory (MiB)",
}

def load(path):
    d = json.loads(Path(path).read_text(encoding="utf-8"))
    if (not isinstance(d, dict) or type(d.get("schema")) is not int or d["schema"] != 1
            or d.get("completed") is not True or not isinstance(d.get("metrics"), dict)):
        raise ValueError(f"{path}: incompatible or incomplete report")
    return d

def mean(report, key):
    x = report["metrics"].get(key)
    if x is None:
        return None
    if not isinstance(x, dict):
        raise ValueError(f"invalid metric: {key}")
    n = x.get("samples")
    if type(n) is not int or not 1 <= n <= report["duration_requested_s"]:
        raise ValueError(f"invalid sample count: {key}")
    for field in ("mean", "p95", "max"):
        v = x.get(field)
        if (type(v) not in (int, float) or not math.isfinite(v) or v < 0
                or ("_pct_" in key and v > 100)):
            raise ValueError(f"invalid {field}: {key}")
    if max(x["mean"], x["p95"]) > x["max"]:
        raise ValueError(f"inconsistent maximum: {key}")
    return float(x["mean"])

def comparison(a,b):
    for report, expected in ((a, "replay"), (b, "usb")):
        duration = report.get("duration_requested_s")
        elapsed = report.get("elapsed_s")
        cores = report.get("logical_cpu_count")
        if (report.get("completed") is not True or report.get("source") != expected
                or type(duration) is not int or not 1 <= duration <= 3600
                or type(elapsed) not in (int, float) or not math.isfinite(elapsed)
                or not duration <= elapsed < duration + 1
                or type(cores) is not int or cores < 1
                or type(report.get("hardware_decode_requested")) is not bool):
            raise ValueError(f"expected complete, timed {expected} report")
    for field in ("logical_cpu_count", "duration_requested_s", "hardware_decode_requested", "version"):
        if a.get(field) != b.get(field):
            raise ValueError(f"{field} differs between runs")
    rows = ["| Metric | Reference mean | Mirror mean | Mirror / reference |", "|---|---:|---:|---:|"]
    def display(v):
        return "N/A" if v is None else f"{v:.2f}"
    for key, label in METRICS.items():
        av, bv = mean(a,key), mean(b,key)
        counts = [(r["metrics"].get(key) or {}).get("samples", 0) for r in (a, b)]
        label += f" (n={counts[0]}/{counts[1]})"
        rel = "N/A"
        if min(counts) == a["duration_requested_s"] and av and bv is not None:
            rel = f"{bv/av:.2f}x"
        rows.append(f"| {label} | {display(av)} | {display(bv)} | {rel} |")
    return "\n".join(rows)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference"); parser.add_argument("mirror")
    args = parser.parse_args()
    a,b = load(args.reference),load(args.mirror)
    print("Compare only runs on the same PC, with equivalent source, dimensions, fps, codec and display settings.")
    print("Reference:", a.get("source"), "| Mirror:",b.get("source"))
    print("Requested hardware decode:", a.get("hardware_decode_requested"), b.get("hardware_decode_requested"), "(actual path requires verification)")
    print(comparison(a,b))
if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, TypeError, KeyError, OverflowError) as exc:
        raise SystemExit(f"Error: {exc}")
