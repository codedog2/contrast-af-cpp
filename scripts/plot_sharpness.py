"""Plot sharpness metric curves over a focus bracket.

Reads a CSV produced by `af_select --csv FILE` and renders one figure
showing all three metrics normalised to [0, 1]. The peak of each curve
indicates the in-focus frame for that metric.

Usage:
    python plot_sharpness.py results/sharpness.csv [--out results/sharpness.png]
"""
from __future__ import annotations

import argparse
import csv
from pathlib import Path

import matplotlib.pyplot as plt


def load_csv(path: Path) -> tuple[list[int], list[str], dict[str, list[float]]]:
    metrics = {"variance_of_laplacian": [], "tenengrad": [], "modified_laplacian": []}
    indices: list[int] = []
    filenames: list[str] = []
    with path.open(newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            indices.append(int(row["index"]))
            filenames.append(row["filename"])
            for k in metrics:
                metrics[k].append(float(row[k]))
    return indices, filenames, metrics


def normalise(v: list[float]) -> list[float]:
    if not v:
        return v
    lo, hi = min(v), max(v)
    if hi - lo < 1e-12:
        return [0.0] * len(v)
    return [(x - lo) / (hi - lo) for x in v]


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("csv", type=Path)
    p.add_argument("--out", type=Path, default=None,
                   help="Output PNG path (default: <csv>.png)")
    args = p.parse_args()

    if not args.csv.exists():
        print(f"CSV not found: {args.csv}")
        return 1

    indices, filenames, metrics = load_csv(args.csv)
    if not indices:
        print("CSV is empty.")
        return 1

    out_path = args.out if args.out else args.csv.with_suffix(".png")

    fig, ax = plt.subplots(figsize=(9, 5))

    label_map = {
        "variance_of_laplacian": "Variance of Laplacian",
        "tenengrad":             "Tenengrad",
        "modified_laplacian":    "Modified Laplacian",
    }
    color_map = {
        "variance_of_laplacian": "#1f77b4",
        "tenengrad":             "#d62728",
        "modified_laplacian":    "#2ca02c",
    }

    for key, raw in metrics.items():
        vals = normalise(raw)
        ax.plot(indices, vals, marker="o", label=label_map[key], color=color_map[key])
        peak = max(range(len(vals)), key=lambda i: vals[i])
        ax.axvline(peak, color=color_map[key], linestyle=":", alpha=0.4)

    ax.set_xlabel("Frame index in focus bracket")
    ax.set_ylabel("Normalised sharpness score")
    ax.set_title("Contrast-Detection AF — sharpness curves")
    ax.set_xticks(indices)
    ax.grid(True, alpha=0.3)
    ax.legend(loc="lower center")

    plt.tight_layout()
    plt.savefig(out_path, dpi=140)
    print(f"Wrote {out_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
