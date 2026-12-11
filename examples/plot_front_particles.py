"""Plot particles at the cryostat front face that also crossed both trigger planes.

Reads the RNTuple written by reformat_g4bl (H4 or H2) and selects every particle
whose crossings include VirtualDetector/TRIG1, VirtualDetector/TRIG2, and the
front face (Detector/NP04front for H4, Detector/NP02front for H2). For each one
it takes the first front-face crossing and histograms x, y, z (mm) and
Px, Py, Pz (MeV/c), stacked by particle species.

Front-face values are in the detector-local frame (G4beamline coordinates=local):
the face is the plane z = 0, and the beam enters at an angle, so Px and Py are
not centred on zero.

Usage:
    python examples/plot_front_particles.py out.root                 # writes out_front_particles.png
    python examples/plot_front_particles.py h2.root -o h2_front.png --csv h2_front.csv

Needs uproot, awkward, numpy, matplotlib (no ROOT).
"""

import argparse
import csv
import sys
from pathlib import Path

import awkward as ak
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import uproot

TRIGGERS = ("VirtualDetector/TRIG1", "VirtualDetector/TRIG2")
FRONTS = {"Detector/NP04front": ("H4", "NP04"), "Detector/NP02front": ("H2", "NP02")}
VARIABLES = [("x", "mm"), ("y", "mm"), ("z", "mm"), ("Px", "MeV/c"), ("Py", "MeV/c"), ("Pz", "MeV/c")]

# Fixed colour per species (categorical slots 1-5, validated for stacking), so a
# species keeps its colour across files; everything else is "Other" in grey.
SPECIES = [
    (-11, "e⁺", "#257de0"),
    (211, "π⁺", "#f47230"),
    (2212, "p", "#00b894"),
    (-13, "μ⁺", "#f2a600"),
    (321, "K⁺", "#ee7fac"),
]
OTHER = ("Other", "#9c9c9c")

INK, INK_2, GRID, AXIS = "#191919", "#666666", "#e7e7e7", "#c2c2c2"


def select(filename, step, max_entries):
    """Return per-particle numpy arrays at the first front-face crossing, and the front plane name."""
    nt = uproot.open(filename)["tree"]
    n_total = nt.num_entries if max_entries is None else min(nt.num_entries, max_entries)
    columns = ["EventID", "TrackID", "PDGid", "x", "y", "z", "Px", "Py", "Pz", "t"]
    out = {c: [] for c in columns}
    fronts_seen = set()
    n_multi = 0

    for start in range(0, n_total, step):
        stop = min(start + step, n_total)
        read = lambda f: nt[f"particle_map.1.{f}"].array(entry_start=start, entry_stop=stop)

        det = read("detectors")                         # events * particles * crossings
        front_names = list(FRONTS)
        front = det == front_names[0]
        for name in front_names[1:]:
            front = front | (det == name)
        keep = ak.any(front, axis=-1)
        for trig in TRIGGERS:
            keep = keep & ak.any(det == trig, axis=-1)  # events * particles
        if not ak.any(keep):
            continue

        fronts_seen |= set(ak.flatten(det[front], axis=None).tolist())
        front_sel = front[keep]
        n_multi += int(ak.sum(ak.sum(front_sel, axis=-1) > 1))
        first = ak.argmax(front_sel, axis=-1, keepdims=True)  # first front-face crossing

        for c in columns:
            values = read(c)[keep]
            if values.ndim == 3:                         # per-crossing vector: take the front-face one
                values = values[first]
            out[c].append(ak.to_numpy(ak.flatten(values, axis=None)))
        print(f"  entries {start:>10}-{stop:<10} selected so far: {sum(len(a) for a in out['PDGid'])}", file=sys.stderr)

    data = {c: (np.concatenate(v) if v else np.array([])) for c, v in out.items()}
    if len(fronts_seen) > 1:
        sys.exit(f"Found more than one front plane in the file: {sorted(fronts_seen)}")
    front_name = fronts_seen.pop() if fronts_seen else None
    return data, front_name, n_total, n_multi


def species_groups(pdg):
    """(label, colour, mask) per species present, in the fixed stacking order."""
    groups = []
    known = np.zeros(len(pdg), dtype=bool)
    for code, label, colour in SPECIES:
        mask = pdg == code
        known |= mask
        if mask.any():
            groups.append((label, colour, mask))
    if (~known).any():
        groups.append((OTHER[0], OTHER[1], ~known))
    return groups


def print_table(data, groups):
    header = f"{'species':<8}{'N':>7}" + "".join(f"{v + ' mean':>12}{v + ' rms':>11}" for v, _ in VARIABLES)
    print(header)
    rows = groups + [("all", None, np.ones(len(data["PDGid"]), dtype=bool))]
    for label, _, mask in rows:
        cells = "".join(f"{data[v][mask].mean():12.1f}{data[v][mask].std():11.1f}" for v, _ in VARIABLES)
        print(f"{label:<8}{int(mask.sum()):>7}{cells}")
    other = sorted(set(data["PDGid"][~np.isin(data["PDGid"], [s[0] for s in SPECIES])].astype(int).tolist()))
    if other:
        print(f"'Other' PDG codes: {other}")


def plot(data, groups, front_name, n_multi, bins, output):
    beamline, plane = FRONTS[front_name]
    n = len(data["PDGid"])
    plt.rcParams.update({
        "font.family": "sans-serif", "font.size": 9,
        "text.color": INK, "axes.labelcolor": INK_2,
        "xtick.color": INK_2, "ytick.color": INK_2,
        "axes.edgecolor": AXIS, "axes.linewidth": 0.8,
    })
    # Explicit layout, top to bottom: title, legend row, 2x3 panels, caveat
    fig, axes = plt.subplots(2, 3, figsize=(11, 6.8))
    top = 0.86 if len(groups) > 1 else 0.91             # no legend row for a single species
    fig.subplots_adjust(left=0.06, right=0.99, top=top, bottom=0.11, hspace=0.38, wspace=0.24)
    fig.suptitle(f"{beamline}: particles at the {plane} front face that crossed TRIG1 and TRIG2 (N = {n})",
                 fontsize=12, color=INK, x=0.01, y=0.985, ha="left", va="top")

    for ax, (var, unit) in zip(axes.flat, VARIABLES):
        values = data[var]
        lo, hi = values.min(), values.max()
        constant = hi - lo < 1e-6                        # e.g. z: every crossing is on the front-face plane
        if constant:
            edges = np.linspace(lo - 1, hi + 1, bins + 1)
        else:
            edges = np.histogram_bin_edges(values, bins=bins, range=(lo, hi))
        ax.hist([values[m] for _, _, m in groups], bins=edges, stacked=True,
                color=[c for _, c, _ in groups], label=[f"{l} ({int(m.sum())})" for l, _, m in groups],
                edgecolor="white", linewidth=0.6, zorder=2)
        if constant:
            note = f"all {n} at {var} = {lo:.4g} {unit}"
            if var == "z":
                note += "\n(the front-face plane)"
            ax.set_ylim(0, n * 1.35)                     # headroom so the note clears the spike
            ax.text(0.98, 0.96, note, transform=ax.transAxes, ha="right", va="top", color=INK_2, fontsize=8)
        ax.set_xlabel(f"{var} ({unit})")
        ax.set_ylabel(f"particles / {edges[1] - edges[0]:.3g} {unit}")
        ax.grid(axis="y", color=GRID, linewidth=0.6, zorder=0)
        for side in ("top", "right"):
            ax.spines[side].set_visible(False)

    # Legend on its own row under the title (only when there is more than one species)
    handles, labels = axes.flat[0].get_legend_handles_labels()
    if len(groups) > 1:
        fig.legend(handles, labels, loc="upper left", bbox_to_anchor=(0.005, 0.945), ncol=len(groups),
                   frameon=False, fontsize=9, labelcolor=INK, handlelength=1.2, columnspacing=1.6)
    caveat = (f"{plane}front detector-local frame (front face at z = 0; the beam enters at an angle, so Px, Py ≠ 0). "
              f"First front-face crossing per particle")
    if n_multi:
        caveat += f" ({n_multi} particle{'s' if n_multi > 1 else ''} crossed it more than once)"
    if len(groups) > 1:
        caveat += ". Stacked by species."
    else:
        caveat += f". All particles are {groups[0][0]}."
    fig.text(0.01, 0.015, caveat, color=INK_2, fontsize=8, ha="left", va="bottom")
    fig.savefig(output, dpi=150, bbox_inches="tight", facecolor="white")


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    parser.add_argument("input", help="reformat_g4bl output file (RNTuple 'tree')")
    parser.add_argument("-o", "--output", help="output image (default: <input>_front_particles.png)")
    parser.add_argument("--csv", help="also write the selected particles to this CSV file")
    parser.add_argument("--bins", type=int, default=40, help="histogram bins (default 40)")
    parser.add_argument("--step", type=int, default=1_000_000, help="entries read per chunk (default 1e6)")
    parser.add_argument("--max-entries", type=int, help="only read the first N entries (quick look)")
    args = parser.parse_args()

    data, front_name, n_read, n_multi = select(args.input, args.step, args.max_entries)
    n = len(data["PDGid"])
    print(f"{args.input}: read {n_read} entries, selected {n} particles"
          + (f" at {front_name}" if front_name else ""))
    if n == 0:
        sys.exit("No particle crossed TRIG1, TRIG2 and the front face; nothing to plot.")

    groups = species_groups(data["PDGid"])
    print_table(data, groups)

    if args.csv:
        with open(args.csv, "w", newline="") as f:
            writer = csv.writer(f)
            writer.writerow(data.keys())
            writer.writerows(zip(*data.values()))
        print(f"wrote {args.csv}")

    output = args.output or f"{Path(args.input).stem}_front_particles.png"
    plot(data, groups, front_name, n_multi, args.bins, output)
    print(f"wrote {output}")


if __name__ == "__main__":
    main()
