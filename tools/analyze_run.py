"""
Analyse an EVER data log from the SD card.

    python3 tools/analyze_run.py RUN_003.CSV            # summary + charts window
    python3 tools/analyze_run.py RUN_003.CSV -o run3.png # save charts to a file

Requires: pip install matplotlib
"""
import argparse
import csv
import sys


def load(path):
    with open(path, newline="") as f:
        rows = [{k: float(v) for k, v in r.items()} for r in csv.DictReader(f)]
    if not rows:
        sys.exit("The log file is empty.")
    return {k: [r[k] for r in rows] for k in rows[0]}


def boost_windows(t, boost):
    """(start, end) times of each boost."""
    out, start = [], None
    for ti, b in zip(t, boost):
        if b and start is None:
            start = ti
        elif not b and start is not None:
            out.append((start, ti))
            start = None
    if start is not None:
        out.append((start, t[-1]))
    return out


def summary(d):
    t = d["time_s"]
    dur = t[-1] - t[0]
    dist = d["distance_km"][-1] - d["distance_km"][0]
    energy = d["energy_used_wh"][-1] - d["energy_used_wh"][0]
    boosts = boost_windows(t, d["boost"])
    temps = [x for x in d["batt_temp_c"] if x > -50]
    lines = [
        f"Duration          {dur / 60:6.1f} min",
        f"Distance          {dist:6.2f} km",
        f"Top speed         {max(d['speed_kmh']):6.1f} km/h",
        f"Average speed     {dist / (dur / 3600) if dur else 0:6.1f} km/h",
        f"Energy used       {energy:6.1f} Wh",
        f"Consumption       {energy / dist if dist > 0.01 else 0:6.1f} Wh/km",
        f"Peak power        {max(d['power_w']):6.0f} W",
        f"Battery           {d['soc_pct'][0]:5.1f} % -> {d['soc_pct'][-1]:.1f} %",
        f"Battery temp max  {max(temps) if temps else float('nan'):6.1f} C",
        f"Boosts used       {len(boosts):6d}",
    ]
    return "\n".join(lines), boosts


def plot(d, boosts, title, out):
    import matplotlib.pyplot as plt

    t = [x / 60 for x in d["time_s"]]
    panels = [
        ("speed_kmh", "Speed (km/h)", "#38bdf8"),
        ("power_w", "Power (W)", "#f97316"),
        ("soc_pct", "Battery (%)", "#22c55e"),
        ("batt_temp_c", "Battery temp (°C)", "#ef4444"),
    ]
    fig, axes = plt.subplots(len(panels), 1, figsize=(11, 9), sharex=True)
    for ax, (key, label, color) in zip(axes, panels):
        ax.plot(t, d[key], color=color, lw=1.2)
        ax.set_ylabel(label)
        ax.grid(alpha=0.3)
        for s, e in boosts:
            ax.axvspan(s / 60, e / 60, color="#facc15", alpha=0.25, lw=0)
    axes[0].set_title(f"{title}   (yellow = 5 s boost)")
    axes[-1].set_xlabel("Time (min)")
    fig.tight_layout()
    if out:
        fig.savefig(out, dpi=120)
        print(f"Saved {out}")
    else:
        plt.show()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("log", help="RUN_xxx.CSV from the SD card")
    ap.add_argument("-o", "--output", help="save charts to this image instead of showing them")
    ap.add_argument("--no-plot", action="store_true", help="print the summary only")
    a = ap.parse_args()
    d = load(a.log)
    text, boosts = summary(d)
    print(text)
    if not a.no_plot:
        plot(d, boosts, a.log, a.output)


if __name__ == "__main__":
    main()
