#!/usr/bin/env python3
"""
plot_charts.py
Generates three publication-quality charts (300 DPI) from benchmark_results.csv
produced by registration_bench (menu option 3).

Usage:
    python3 plot_charts.py [benchmark_results.csv]

Requires: matplotlib, pandas, numpy
"""
import sys
from pathlib import Path

import matplotlib
matplotlib.use("Agg")  # headless-safe rendering
import matplotlib.pyplot as plt
import matplotlib.ticker as ticker
import numpy as np
import pandas as pd

DPI = 300
STRUCTURES = ["LinkedList", "SortedVector", "HashSet"]
SPECIAL_PATTERNS = ["Random", "Sorted", "ReverseSorted", "CollisionHeavy"]
SPECIAL_LABELS = ["Random", "Sorted", "Reverse-Sorted", "Collision-Heavy"]
COLORS = {"LinkedList": "#d62728", "SortedVector": "#1f77b4", "HashSet": "#2ca02c"}
MARKERS = {"LinkedList": "s", "SortedVector": "o", "HashSet": "^"}


def load_data(csv_path: Path):
    """Return (completed summary rows, skipped summary rows)."""
    df = pd.read_csv(csv_path, dtype={"status": str})
    summary = df[df["record_type"] == "summary"].copy()
    skipped = summary[summary["status"].fillna("").str.startswith("SKIPPED")].copy()
    ok = summary[summary["status"] == "OK"].copy()
    for col in ["n", "mean_ms", "median_ms", "stddev_ms", "memory_bytes", "operations"]:
        ok[col] = pd.to_numeric(ok[col], errors="coerce")
    return ok, skipped


def style_n_axis(ax, ns):
    ax.set_xscale("log")
    ax.set_xticks(list(ns))
    ax.set_xticklabels([f"{int(x):,}" for x in ns])
    ax.minorticks_off()
    ax.set_xlabel("Input size N (number of registrations)", fontsize=11)


def add_footnote(fig, skipped, pattern):
    rows = skipped[skipped["pattern"] == pattern]
    if rows.empty:
        return
    text = "Missing points: " + ", ".join(f"{r.structure} at N={int(r.n):,}" for r in rows.itertuples())
    fig.text(0.01, 0.01, text, fontsize=8, style="italic", ha="left")


def plot_time_vs_n(ok, skipped, out_path: Path):
    data = ok[(ok["pattern"] == "Random") & (ok["mean_ms"] > 0)]  # log scale needs positive values
    fig, ax = plt.subplots(figsize=(8, 5.5))
    for s in STRUCTURES:
        d = data[data["structure"] == s].sort_values("n")
        if d.empty:
            continue
        ax.errorbar(d["n"], d["mean_ms"], yerr=d["stddev_ms"], label=s, color=COLORS[s],
                    marker=MARKERS[s], linewidth=2, capsize=4)
    ax.set_yscale("log")
    style_n_axis(ax, sorted(ok["n"].dropna().unique()))
    ax.set_ylabel("Execution time (ms, log scale)", fontsize=11)
    ax.set_title("Execution time vs. input size (Random pattern, mean ± SD over 5 trials)", fontsize=12)
    ax.grid(True, which="major", linestyle=":", alpha=0.5)
    ax.legend(frameon=True)
    add_footnote(fig, skipped, "Random")
    fig.tight_layout(rect=[0, 0.04, 1, 1])
    fig.savefig(out_path, dpi=DPI, bbox_inches="tight")
    plt.close(fig)


def plot_memory_vs_n(ok, skipped, out_path: Path):
    data = ok[ok["pattern"] == "Random"].copy()
    data["memory_kb"] = data["memory_bytes"] / 1024.0
    fig, ax = plt.subplots(figsize=(8, 5.5))
    for s in STRUCTURES:
        d = data[data["structure"] == s].sort_values("n")
        if d.empty:
            continue
        ax.plot(d["n"], d["memory_kb"], label=s, color=COLORS[s],
                marker=MARKERS[s], linewidth=2)
    style_n_axis(ax, sorted(ok["n"].dropna().unique()))
    ax.set_ylabel("Estimated memory (KB)", fontsize=11)
    ax.set_title("Estimated memory vs. input size (Random pattern)", fontsize=12)
    ax.grid(True, linestyle=":", alpha=0.5)
    ax.legend(frameon=True)
    add_footnote(fig, skipped, "Random")
    fig.tight_layout(rect=[0, 0.04, 1, 1])
    fig.savefig(out_path, dpi=DPI, bbox_inches="tight")
    plt.close(fig)


def plot_special_cases(ok, out_path: Path, n: int = 10000):
    data = ok[ok["n"] == n]
    x = np.arange(len(SPECIAL_PATTERNS))
    width = 0.27
    fig, ax = plt.subplots(figsize=(9, 5.5))
    for i, s in enumerate(STRUCTURES):
        vals, errs = [], []
        for p in SPECIAL_PATTERNS:
            row = data[(data["structure"] == s) & (data["pattern"] == p)]
            vals.append(row["mean_ms"].iloc[0] if not row.empty else np.nan)
            errs.append(row["stddev_ms"].iloc[0] if not row.empty else 0.0)
        ax.bar(x + (i - 1) * width, vals, width, yerr=errs, capsize=3, label=s,
               color=COLORS[s], edgecolor="black", linewidth=0.5)
    ax.set_xticks(x)
    ax.set_xticklabels(SPECIAL_LABELS, fontsize=10)
    ax.set_ylabel("Mean execution time (ms)", fontsize=11)
    ax.set_title(f"Special cases at N = {n:,} (mean ± SD, 5 trials)", fontsize=12)
    ax.grid(True, axis="y", linestyle=":", alpha=0.5)
    ax.legend(frameon=True)
    fig.tight_layout()
    fig.savefig(out_path, dpi=DPI, bbox_inches="tight")
    plt.close(fig)


def main():
    csv_path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("benchmark_results.csv")
    if not csv_path.exists():
        sys.exit(f"Error: {csv_path} not found. Run menu option 3 of registration_bench first.")

    ok, skipped = load_data(csv_path)
    if ok.empty:
        sys.exit("Error: no completed summary rows found in the CSV.")

    plot_time_vs_n(ok, skipped, Path("time_vs_n_logscale.png"))
    plot_memory_vs_n(ok, skipped, Path("memory_vs_n.png"))
    plot_special_cases(ok, Path("special_cases_n10000.png"), n=10000)
    print("Saved: time_vs_n_logscale.png, memory_vs_n.png, special_cases_n10000.png (300 DPI)")


if __name__ == "__main__":
    main()
