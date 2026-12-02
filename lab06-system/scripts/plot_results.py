import csv
import statistics
from pathlib import Path
import matplotlib.pyplot as plt


def load_experiments(csv_path: Path):
    groups = {}
    with csv_path.open("r", encoding="utf-8-sig", newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            cfg = row["config"].strip()
            elapsed = float(row["elapsed_ms"].strip().replace(",", "."))
            found = int(row["found_count"].strip())
            scanned = int(row["scanned_count"].strip())
            if cfg not in groups:
                groups[cfg] = {"elapsed": [], "found": [], "scanned": []}
            groups[cfg]["elapsed"].append(elapsed)
            groups[cfg]["found"].append(found)
            groups[cfg]["scanned"].append(scanned)
    return groups


def print_summary_table(groups):
    header = (
        f"{'Конфигурация':<18} | {'Зап.1':>8} | {'Зап.2':>8} | "
        f"{'Зап.3':>8} | {'Среднее':>9} | {'Найдено':>7} | {'Проскан.':>8}"
    )
    print(header)
    print("-" * len(header))
    for cfg, data in groups.items():
        runs = data["elapsed"]
        r1 = f"{runs[0]:.2f}" if len(runs) > 0 else "-"
        r2 = f"{runs[1]:.2f}" if len(runs) > 1 else "-"
        r3 = f"{runs[2]:.2f}" if len(runs) > 2 else "-"
        mean_val = statistics.mean(runs)
        found_val = data["found"][0]
        scanned_val = data["scanned"][0]
        print(
            f"{cfg:<18} | {r1:>8} | {r2:>8} | "
            f"{r3:>8} | {mean_val:>9.2f} | {found_val:>7} | {scanned_val:>8}"
        )


def plot_time_vs_depth(groups, out_path: Path):
    configs = list(groups.keys())
    x = list(range(len(configs)))
    means = [statistics.mean(groups[c]["elapsed"]) for c in configs]
    mins = [means[i] - min(groups[c]["elapsed"]) for i, c in enumerate(configs)]
    maxs = [max(groups[c]["elapsed"]) - means[i] for i, c in enumerate(configs)]

    fig, ax = plt.subplots(figsize=(9, 5.5))

    for i, c in enumerate(configs):
        vals = groups[c]["elapsed"]
        ax.scatter(
            [i] * len(vals),
            vals,
            color="#5B8FF9",
            alpha=0.7,
            zorder=3,
            label="Отдельные запуски" if i == 0 else None,
        )

    ax.errorbar(
        x,
        means,
        yerr=[mins, maxs],
        fmt="-o",
        color="#1F4E79",
        ecolor="#8C96A5",
        elinewidth=1.5,
        capsize=5,
        linewidth=2.2,
        markersize=7,
        zorder=4,
        label="Среднее время (разброс min-max)",
    )

    for i, m in enumerate(means):
        top = max(groups[configs[i]]["elapsed"])
        ax.annotate(
            f"{m:.2f} мс",
            xy=(i, top),
            xytext=(0, 8),
            textcoords="offset points",
            ha="center",
            fontsize=9,
            fontweight="bold",
            color="#1F4E79",
        )

    max_y = max(max(g["elapsed"]) for g in groups.values())
    ax.set_title(
        "Зависимость времени поиска разделов реестра от глубины обхода",
        fontsize=12,
        pad=12,
    )
    ax.set_xlabel("Конфигурация (глубина обхода, уровни)", fontsize=10)
    ax.set_ylabel("Время выполнения, мс", fontsize=10)
    ax.set_xticks(x)
    ax.set_xticklabels(configs)
    ax.set_ylim(0, max_y * 1.18)
    ax.grid(True, linestyle="--", alpha=0.5)
    ax.legend(loc="upper left")

    fig.tight_layout()
    fig.savefig(out_path, dpi=200)
    plt.close(fig)


def plot_counts_vs_depth(groups, out_path: Path):
    configs = list(groups.keys())
    x = list(range(len(configs)))
    width = 0.36

    scanned_vals = [groups[c]["scanned"][0] for c in configs]
    found_vals = [groups[c]["found"][0] for c in configs]

    fig, ax = plt.subplots(figsize=(9, 5.5))

    bars_scanned = ax.bar(
        [i - width / 2 for i in x],
        scanned_vals,
        width=width,
        color="#4C78A8",
        label="Просканировано разделов, шт.",
    )
    bars_found = ax.bar(
        [i + width / 2 for i in x],
        found_vals,
        width=width,
        color="#F58518",
        label="Найдено совпадений, шт.",
    )

    for bar in bars_scanned:
        h = bar.get_height()
        ax.annotate(
            f"{int(h)}",
            xy=(bar.get_x() + bar.get_width() / 2, h),
            xytext=(0, 4),
            textcoords="offset points",
            ha="center",
            fontsize=9,
        )

    for bar in bars_found:
        h = bar.get_height()
        ax.annotate(
            f"{int(h)}",
            xy=(bar.get_x() + bar.get_width() / 2, h),
            xytext=(0, 4),
            textcoords="offset points",
            ha="center",
            fontsize=9,
        )

    ax.set_title(
        "Количество просканированных и найденных разделов при разной глубине",
        fontsize=12,
        pad=12,
    )
    ax.set_xlabel("Конфигурация (глубина обхода, уровни)", fontsize=10)
    ax.set_ylabel("Количество разделов, шт.", fontsize=10)
    ax.set_xticks(x)
    ax.set_xticklabels(configs)
    ax.set_ylim(0, max(scanned_vals) * 1.15)
    ax.grid(True, axis="y", linestyle="--", alpha=0.5)
    ax.legend(loc="upper left")

    fig.tight_layout()
    fig.savefig(out_path, dpi=200)
    plt.close(fig)


def main():
    base_dir = Path(__file__).resolve().parent.parent
    csv_path = base_dir / "data" / "experiments.csv"
    diagrams_dir = base_dir / "diagrams"
    diagrams_dir.mkdir(parents=True, exist_ok=True)

    groups = load_experiments(csv_path)
    print_summary_table(groups)

    time_chart = diagrams_dir / "results_time_vs_depth.png"
    counts_chart = diagrams_dir / "results_counts_vs_depth.png"

    plot_time_vs_depth(groups, time_chart)
    plot_counts_vs_depth(groups, counts_chart)

    print(f"\nSaved: {time_chart}")
    print(f"Saved: {counts_chart}")


if __name__ == "__main__":
    main()