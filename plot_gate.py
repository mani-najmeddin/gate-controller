import csv
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import Patch

STATE_NAMES = ["Closed", "Opening", "Open", "Closing", "Fault"]
STATE_COLORS = ["#e8eef2", "#cfe8d5", "#9fd3ad", "#f6e3b4", "#f2b8b5"]


def load(path):
    rows = []
    with open(path, newline="") as f:
        for r in csv.DictReader(f):
            rows.append({k: float(v) for k, v in r.items()})
    return rows


def shade_states(ax, rows):
    start = rows[0]["time_s"]
    current = int(rows[0]["state"])
    for prev, row in zip(rows, rows[1:]):
        s = int(row["state"])
        if s != current:
            ax.axvspan(start, row["time_s"], color=STATE_COLORS[current], alpha=0.9, lw=0)
            start = row["time_s"]
            current = s
    ax.axvspan(start, rows[-1]["time_s"], color=STATE_COLORS[current], alpha=0.9, lw=0)


def main(csv_path, png_path):
    rows = load(csv_path)
    t = [r["time_s"] for r in rows]

    fig, (ax1, ax2) = plt.subplots(
        2, 1, figsize=(11, 6.5), sharex=True, gridspec_kw={"height_ratios": [3, 1.6]}
    )

    shade_states(ax1, rows)
    ax1.plot(t, [r["position_deg"] for r in rows], color="#1b3a4b", linewidth=1.8)
    ax1.set_ylabel("gate angle [deg]")
    ax1.set_ylim(-5, 115)
    ax1.set_title("Gate controller, 150 second scenario")
    handles = [Patch(color=STATE_COLORS[i], label=STATE_NAMES[i]) for i in range(5)]
    ax1.legend(handles=handles, ncol=5, loc="upper center", fontsize=8, frameon=False)

    signals = [
        ("vehicle", "vehicle"),
        ("obstruction", "obstruction"),
        ("reset", "reset button"),
        ("lamp", "warning lamp"),
    ]
    for i, (key, label) in enumerate(signals):
        base = (len(signals) - 1 - i) * 1.4
        ax2.fill_between(
            t, base, [base + r[key] for r in rows], step="post", color="#1b3a4b", alpha=0.75
        )
        ax2.text(151, base + 0.2, label, fontsize=8, va="bottom")

    ax2.set_yticks([])
    ax2.set_xlabel("time [s]")
    ax2.set_xlim(0, 150)
    ax2.set_ylim(-0.2, 5.6)

    fig.tight_layout()
    fig.subplots_adjust(right=0.9)
    fig.savefig(png_path, dpi=140)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
