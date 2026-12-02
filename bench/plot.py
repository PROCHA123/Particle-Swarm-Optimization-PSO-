#!/usr/bin/env python3
"""
plot.py - Generador de graficas de Speedup y Eficiencia para pso-cpp.

QUE hace: Lee benchmark.csv generado por pso_bench y grafica el speedup real
          frente al speedup lineal ideal (y la eficiencia paralela) con matplotlib.
POR QUE existe: Permite visualizar rapidamente el escalamiento del ThreadPool con
                1, 2, 4 y 8 hilos para reportes universitarios.
REQUISITO: Rendimiento (bench/plot.py con matplotlib).
RESPONSABLE: Integrantes C y D.
"""

import argparse
import csv
import sys
from pathlib import Path


def load_parallel_rows(csv_path: Path):
    if not csv_path.exists():
        raise FileNotFoundError(f"No se encontro el archivo CSV: {csv_path}")

    threads = []
    speedups = []
    efficiencies = []
    meta = {}

    with csv_path.open("r", encoding="utf-8", newline="") as handle:
        reader = csv.DictReader(handle)
        for row in reader:
            if not meta:
                meta = {
                    "particles": row.get("particles", "?"),
                    "dim": row.get("dim", "?"),
                    "iters": row.get("iters", "?"),
                }
            if row["mode"].strip().lower() == "parallel":
                threads.append(int(row["threads"]))
                speedups.append(float(row["speedup"]))
                efficiencies.append(float(row["efficiency"]) * 100.0)

    if not threads:
        raise ValueError("El archivo CSV no contiene filas de modo 'Parallel'.")

    return threads, speedups, efficiencies, meta


def main():
    parser = argparse.ArgumentParser(description="Grafica speedup y eficiencia desde benchmark.csv")
    parser.add_argument("--input", default="benchmark.csv", help="Ruta al archivo benchmark.csv")
    parser.add_argument("--output", default="speedup.png", help="Ruta de la imagen PNG de salida")
    parser.add_argument("--no-show", action="store_true", help="No abrir ventana interactiva")
    args = parser.parse_args()

    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print(
            "Error: matplotlib no esta instalado. Instala con: pip install matplotlib",
            file=sys.stderr,
        )
        return 1

    try:
        threads, speedups, efficiencies, meta = load_parallel_rows(Path(args.input))
    except Exception as exc:
        print(f"Error leyendo CSV: {exc}", file=sys.stderr)
        return 1

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4.8))

    # Grafica 1: Speedup real vs Ideal
    ax1.plot(threads, speedups, marker="o", linewidth=2, label="ParallelPSO (medido)")
    ax1.plot(threads, threads, linestyle="--", color="gray", label="Speedup ideal (y = x)")
    for x_val, y_val in zip(threads, speedups):
        ax1.annotate(f"{y_val:.2f}x", (x_val, y_val), textcoords="offset points", xytext=(0, 8), ha="center")
    ax1.set_title("Speedup vs Numero de Hilos")
    ax1.set_xlabel("Hilos")
    ax1.set_ylabel("Speedup (T_seq / T_par)")
    ax1.set_xticks(threads)
    ax1.grid(True, linestyle=":", alpha=0.6)
    ax1.legend()

    # Grafica 2: Eficiencia (%)
    ax2.bar([str(t) for t in threads], efficiencies, width=0.5)
    ax2.axhline(100.0, linestyle="--", color="gray", label="100% ideal")
    for idx, eff in enumerate(efficiencies):
        ax2.text(idx, eff + 2.0, f"{eff:.1f}%", ha="center", va="bottom", fontsize=9)
    ax2.set_title("Eficiencia Paralela")
    ax2.set_xlabel("Hilos")
    ax2.set_ylabel("Eficiencia (%)")
    ax2.set_ylim(0, max(115.0, max(efficiencies) + 15.0))
    ax2.grid(True, axis="y", linestyle=":", alpha=0.6)
    ax2.legend()

    fig.suptitle(
        f"PSO Benchmark ({meta['particles']} particulas, {meta['dim']} dims, {meta['iters']} iters)",
        fontsize=12,
    )
    fig.tight_layout()
    fig.savefig(args.output, dpi=150)
    print(f"Grafica guardada en: {args.output}")

    if not args.no_show:
        plt.show()

    return 0


if __name__ == "__main__":
    sys.exit(main())
