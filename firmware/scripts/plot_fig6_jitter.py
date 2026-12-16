"""Gera a Fig. 6 (histograma sobreposto de jitter J_k, metrica M1) em padrao IEEE."""

import argparse
import pathlib

import matplotlib.pyplot as plt
import numpy as np


def load_jitter(csv_path: pathlib.Path) -> np.ndarray:
    data = np.loadtxt(csv_path, delimiter=",", skiprows=1)
    if data.ndim == 1:
        return np.array([data[2]], dtype=np.float64)
    return data[:, 2].astype(np.float64)


def print_stats(label: str, j: np.ndarray) -> None:
    abs_j = np.abs(j)
    print(
        f"{label}: N={len(j)}, max|J_k|={abs_j.max():.3f} us, "
        f"mean={j.mean():+.3f} us, std={j.std(ddof=1):.3f} us, "
        f"p99={np.percentile(abs_j, 99):.3f} us"
    )


def plot_fig6(idle_csv: pathlib.Path, loaded_csv: pathlib.Path | None, out_path: pathlib.Path) -> None:
    j_idle = load_jitter(idle_csv)
    print_stats("Backbone idle", j_idle)

    j_loaded = load_jitter(loaded_csv) if loaded_csv is not None else None
    if j_loaded is not None:
        print_stats("Backbone loaded", j_loaded)

    plt.rcParams.update({
        "font.family": "serif",
        "font.size": 9,
        "axes.labelsize": 9,
        "legend.fontsize": 8,
        "xtick.labelsize": 8,
        "ytick.labelsize": 8,
    })

    fig, ax = plt.subplots(figsize=(3.5, 2.35), dpi=300)

    all_vals = j_idle if j_loaded is None else np.concatenate([j_idle, j_loaded])
    lo, hi = float(np.percentile(all_vals, 0.05)), float(np.percentile(all_vals, 99.95))
    pad = max(0.5, 0.1 * (hi - lo))
    bins = np.linspace(lo - pad, hi + pad, 60)

    ax.hist(
        j_idle,
        bins=bins,
        density=True,
        alpha=0.55,
        color="#1f77b4",
        edgecolor="#1f77b4",
        linewidth=0.6,
        label="No CAN load",
    )
    if j_loaded is not None:
        ax.hist(
            j_loaded,
            bins=bins,
            density=True,
            histtype="step",
            color="#d62728",
            linewidth=1.2,
            label="With CAN load",
        )

    ax.axvline(0.0, color="black", linestyle="--", linewidth=0.7, alpha=0.6)
    ax.set_xlabel(r"Release jitter $J_k$ ($\mu$s)")
    ax.set_ylabel("Probability density")
    ymin, ymax = ax.get_ylim()
    ax.set_ylim(ymin, ymax * 1.24)
    ax.grid(True, linestyle=":", linewidth=0.5, alpha=0.6)
    ax.legend(frameon=True, loc="upper center", ncol=2)
    fig.tight_layout()

    out_path.parent.mkdir(parents=True, exist_ok=True)
    fig.savefig(out_path, dpi=300)
    plt.close(fig)
    print(f"Figura gerada: {out_path}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Plotar histograma M1 (Fig. 6)")
    parser.add_argument("--idle", required=True, help="CSV sem carga CAN")
    parser.add_argument("--loaded", default=None, help="CSV com carga CAN")
    parser.add_argument(
        "--out",
        default="paper/figs/jitter_m1.png",
        help="Caminho da figura PNG de saida (padrao: paper/figs/jitter_m1.png)",
    )
    args = parser.parse_args()

    loaded_path = pathlib.Path(args.loaded) if args.loaded else None
    plot_fig6(pathlib.Path(args.idle), loaded_path, pathlib.Path(args.out))


if __name__ == "__main__":
    main()
