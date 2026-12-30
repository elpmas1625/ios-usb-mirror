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
    if d.get("schema") != 1 or not d.get("completed") or not isinstance(d.get("metrics"), dict):
        raise ValueError(f"{path}: incompatible or incomplete report")
    return d

def mean(report, key):
    x = report["metrics"].get(key)
    if x is None:
        return None
    v = x.get("mean")
    if type(v) not in (int,float) or not math.isfinite(v) or v < 0 or x.get("samples", 0) <= 0:
        raise ValueError(f"invalid metric: {key}")
    return float(v)

def comparison(a,b):
    if a.get("logical_cpu_count") != b.get("logical_cpu_count"):
        raise ValueError("logical CPU counts differ; compare on the same machine")
    rows = ["| Metric | Reference mean | Mirror mean | Mirror / reference |", "|---|---:|---:|---:|"]
    def display(v):
        return "N/A" if v is None else f"{v:.2f}"
    for key, label in METRICS.items():
        av, bv = mean(a,key), mean(b,key)
        rel = "N/A" if av is None or bv is None or av <= 0 else f"{bv/av:.2f}x"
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
    except (ValueError, OSError, TypeError, KeyError) as exc:
        raise SystemExit(f"Error: {exc}")
