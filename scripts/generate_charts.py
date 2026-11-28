#!/usr/bin/env python3
"""Generate research benchmark charts from saved evaluation JSON artifacts."""

from __future__ import annotations

import json
from pathlib import Path
from typing import Any

import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt
from matplotlib.ticker import PercentFormatter


ROOT = Path(__file__).resolve().parents[1]
RESULTS_DIR = ROOT / "evaluation" / "results" / "research"
OUTPUT_DIR = ROOT / "assets" / "charts" / "research"

BACKGROUND = "#0F172A"
PRIMARY = "#818CF8"
SECONDARY = "#22D3EE"
ACCENT = "#34D399"
FOREGROUND = "#E2E8F0"
MUTED = "#94A3B8"
GRID = "#334155"

REQUIRED_METRICS = (
    "hit_rate",
    "recall",
    "precision",
    "mrr",
    "latencia_media",
    "total_perguntas",
)


def load_runs() -> tuple[dict[str, Any], list[dict[str, Any]]]:
    """Load and validate the baseline and token-chunking result artifacts."""
    if not RESULTS_DIR.is_dir():
        raise FileNotFoundError(f"Research results directory not found: {RESULTS_DIR}")

    baseline_runs: list[dict[str, Any]] = []
    chunk_runs: list[dict[str, Any]] = []

    for path in sorted(RESULTS_DIR.glob("*.json")):
        with path.open(encoding="utf-8") as artifact_file:
            artifact = json.load(artifact_file)

        parameters = artifact.get("parametros", {})
        metrics = artifact.get("metricas", {})
        missing_metrics = [key for key in REQUIRED_METRICS if key not in metrics]
        if missing_metrics:
            raise ValueError(f"{path.name} is missing metrics: {', '.join(missing_metrics)}")

        question_ids = tuple(sorted(item["id"] for item in artifact.get("resultados", [])))
        run = {
            "path": path,
            "parameters": parameters,
            "metrics": metrics,
            "question_ids": question_ids,
        }

        if "chunk_size" in parameters:
            chunk_size = parameters["chunk_size"]
            overlap_percent = parameters["overlap_percent"]
            expected_overlap = round(chunk_size * overlap_percent / 100)
            if parameters["chunk_overlap"] != expected_overlap:
                raise ValueError(
                    f"{path.name} overlap does not match its recorded percentage"
                )
            if parameters["stride"] != chunk_size - parameters["chunk_overlap"]:
                raise ValueError(f"{path.name} has an inconsistent stride")
            if parameters["top_k"] <= 0:
                raise ValueError(f"{path.name} has an invalid top_k")
            run["chunk_size"] = chunk_size
            chunk_runs.append(run)
        else:
            baseline_runs.append(run)

    if len(baseline_runs) != 1:
        raise ValueError(f"Expected one baseline artifact, found {len(baseline_runs)}")
    if not chunk_runs:
        raise ValueError("No token-chunking result artifacts were found")

    all_runs = [*baseline_runs, *chunk_runs]
    expected_questions = baseline_runs[0]["question_ids"]
    if not expected_questions:
        raise ValueError("Result artifacts do not contain question-level results")
    for run in all_runs:
        if run["question_ids"] != expected_questions:
            raise ValueError(
                f"Question IDs differ in {run['path'].name}; refusing incomparable charts"
            )
        if run["metrics"]["total_perguntas"] != len(expected_questions):
            raise ValueError(
                f"Question count disagrees with results in {run['path'].name}"
            )

    baseline = baseline_runs[0]
    baseline_top_k = baseline["metrics"].get("top_k")
    chunk_top_ks = {run["parameters"]["top_k"] for run in chunk_runs}
    if baseline_top_k is not None and chunk_top_ks != {baseline_top_k}:
        raise ValueError("Baseline and chunking artifacts use different top_k values")
    if len(chunk_top_ks) != 1:
        raise ValueError("Token-chunking artifacts use inconsistent top_k values")

    return baseline, sorted(chunk_runs, key=lambda run: run["chunk_size"])


def configure_plotting() -> None:
    plt.rcParams.update(
        {
            "font.family": "DejaVu Sans",
            "font.size": 10,
            "text.color": FOREGROUND,
            "axes.labelcolor": MUTED,
            "xtick.color": MUTED,
            "ytick.color": MUTED,
            "svg.fonttype": "none",
            "savefig.facecolor": BACKGROUND,
            "figure.facecolor": BACKGROUND,
        }
    )


def make_chart(title: str, ylabel: str) -> tuple[plt.Figure, plt.Axes]:
    fig, ax = plt.subplots(figsize=(10, 5), facecolor=BACKGROUND)
    ax.set_facecolor(BACKGROUND)
    ax.set_title(title, loc="left", color=FOREGROUND, fontsize=16, fontweight="bold", pad=18)
    ax.set_xlabel("Chunk size (tokens)", labelpad=10)
    ax.set_ylabel(ylabel, labelpad=10)
    ax.grid(axis="y", color=GRID, linewidth=0.8, alpha=0.65)
    ax.set_axisbelow(True)
    ax.spines["top"].set_visible(False)
    ax.spines["right"].set_visible(False)
    ax.spines["left"].set_color(GRID)
    ax.spines["bottom"].set_color(GRID)
    ax.tick_params(length=0, pad=8)
    fig.subplots_adjust(left=0.11, right=0.97, top=0.86, bottom=0.17)
    return fig, ax


def save_chunk_sensitivity(chunk_runs: list[dict[str, Any]]) -> Path:
    sizes = [run["chunk_size"] for run in chunk_runs]
    fig, ax = make_chart("Chunk-size sensitivity", "Metric value (0–1)")

    series = (
        ("Precision@K", "precision", SECONDARY),
        ("Recall@K", "recall", PRIMARY),
        ("MRR", "mrr", ACCENT),
    )
    for label, key, color in series:
        values = [run["metrics"][key] for run in chunk_runs]
        ax.plot(
            sizes,
            values,
            label=label,
            color=color,
            linewidth=2.5,
            marker="o",
            markersize=7,
            markeredgecolor=BACKGROUND,
            markeredgewidth=1.5,
            solid_capstyle="round",
        )

    ax.set_xticks(sizes, [f"{size:,}" for size in sizes])
    ax.set_ylim(0, 1)
    ax.legend(frameon=False, ncol=3, loc="upper right", labelcolor=FOREGROUND)
    fig.text(
        0.11,
        0.045,
        "Page-level relevance scored over ranked chunk results; see PoC 02 for metric definitions.",
        color=MUTED,
        fontsize=8,
    )
    return save_figure(fig, "chunk_sensitivity.svg")


def save_retrieval_latency(
    baseline: dict[str, Any], chunk_runs: list[dict[str, Any]]
) -> Path:
    sizes = [run["chunk_size"] for run in chunk_runs]
    latencies_ms = [run["metrics"]["latencia_media"] * 1000 for run in chunk_runs]
    fig, ax = make_chart("Retrieval latency", "Mean retrieval-call latency (ms)")

    ax.plot(
        sizes,
        latencies_ms,
        color=SECONDARY,
        linewidth=2.7,
        marker="o",
        markersize=7,
        markeredgecolor=BACKGROUND,
        markeredgewidth=1.5,
        solid_capstyle="round",
        label="Fixed-token chunking",
    )
    baseline_ms = baseline["metrics"]["latencia_media"] * 1000
    ax.axhline(
        baseline_ms,
        color=ACCENT,
        linewidth=1.7,
        linestyle=(0, (4, 4)),
        label="Character-based baseline",
    )
    ax.set_xticks(sizes, [f"{size:,}" for size in sizes])
    ax.legend(frameon=False, loc="upper right", labelcolor=FOREGROUND)
    fig.text(
        0.11,
        0.045,
        "Includes query embedding; API and runtime variability are not controlled in the artifacts.",
        color=MUTED,
        fontsize=8,
    )
    return save_figure(fig, "retrieval_latency.svg")


def save_hit_rate(baseline: dict[str, Any], chunk_runs: list[dict[str, Any]]) -> Path:
    sizes = [run["chunk_size"] for run in chunk_runs]
    hit_rates = [run["metrics"]["hit_rate"] for run in chunk_runs]
    top_k = chunk_runs[0]["parameters"]["top_k"]
    fig, ax = make_chart(f"Hit Rate@{top_k} by chunk size", "Hit rate")

    ax.plot(
        sizes,
        hit_rates,
        color=ACCENT,
        linewidth=2.7,
        marker="o",
        markersize=7,
        markeredgecolor=BACKGROUND,
        markeredgewidth=1.5,
        solid_capstyle="round",
        label="Fixed-token chunking",
    )
    ax.axhline(
        baseline["metrics"]["hit_rate"],
        color=SECONDARY,
        linewidth=1.7,
        linestyle=(0, (4, 4)),
        label="Character-based baseline",
    )
    ax.set_xticks(sizes, [f"{size:,}" for size in sizes])
    ax.yaxis.set_major_formatter(PercentFormatter(1))
    ax.set_ylim(0, 1)
    ax.legend(frameon=False, loc="lower right", labelcolor=FOREGROUND)
    fig.text(
        0.11,
        0.045,
        "Baseline uses character-sized chunks and is shown as a reference, not a token-size point.",
        color=MUTED,
        fontsize=8,
    )
    return save_figure(fig, "hit_rate.svg")


def save_figure(fig: plt.Figure, filename: str) -> Path:
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    output_path = OUTPUT_DIR / filename
    fig.savefig(output_path, format="svg", facecolor=BACKGROUND)
    plt.close(fig)
    return output_path


def main() -> None:
    configure_plotting()
    baseline, chunk_runs = load_runs()
    output_paths = (
        save_chunk_sensitivity(chunk_runs),
        save_retrieval_latency(baseline, chunk_runs),
        save_hit_rate(baseline, chunk_runs),
    )
    for path in output_paths:
        print(path.relative_to(ROOT))


if __name__ == "__main__":
    main()