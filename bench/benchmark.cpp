/**
 * @file benchmark.cpp
 * @brief Benchmark de rendimiento y escalabilidad (speedup y eficiencia) de ParallelPSO.
 *
 * QUE hace: Mide el tiempo de ejecucion de SequentialPSO y ParallelPSO con 1, 2, 4 y 8 hilos
 *           usando std::chrono::steady_clock, descarta la primera corrida (calentamiento),
 *           calcula mediana, desviacion estandar, speedup y eficiencia, imprime una tabla
 *           en consola y guarda los resultados en benchmark.csv.
 * POR QUE existe: Permite evaluar objetivamente la ganancia real del ThreadPool frente al
 *                 optimizador secuencial. Usa por defecto una carga grande (20,000 particulas,
 *                 200 dimensiones) porque con cargas pequenias (ej. 50 particulas, 5 dims)
 *                 el costo de encolar tareas en ThreadPool, esperar futuros y sincronizar el
 *                 mutex por iteracion supera al tiempo de computo util, dando speedup < 1.
 * REQUISITO: Rendimiento (benchmark.cpp con calentamiento, mediana, stddev, 1/2/4/8 hilos, CSV).
 * RESPONSABLE: Integrantes C y D.
 */

#include "pso/core/Optimizer.hpp"
#include "pso/core/PSOConfig.hpp"
#include "pso/core/Result.hpp"
#include "pso/errors/Exceptions.hpp"
#include "pso/functions/FunctionFactory.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <exception>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct BenchOptions {
    std::string functionName = "rastrigin";
    std::size_t particles = 20000;
    std::size_t dim = 200;
    std::size_t iters = 20;
    std::size_t reps = 3;
    std::string outputCsv = "benchmark.csv";
};

struct BenchRow {
    std::string mode;
    std::size_t threads = 1;
    double medianSeconds = 0.0;
    double stddevSeconds = 0.0;
    double speedup = 1.0;
    double efficiency = 1.0;
    double bestFitness = 0.0;
};

std::size_t parsePositiveSize(const std::string& raw, const std::string& flag) {
    if (raw.empty() || raw[0] == '-') {
        throw pso::InvalidParameterException("Valor entero invalido para " + flag + ": '" + raw + "'");
    }
    std::size_t pos = 0;
    const unsigned long long val = std::stoull(raw, &pos, 10);
    if (pos != raw.size() || val == 0) {
        throw pso::InvalidParameterException(flag + " debe ser un entero > 0");
    }
    return static_cast<std::size_t>(val);
}

BenchOptions parseBenchArgs(int argc, char* argv[]) {
    BenchOptions opts;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto nextVal = [&](const std::string& flag) -> std::string {
            if (i + 1 >= argc) {
                throw pso::ConfigParseException(0, "La opcion '" + flag + "' requiere valor");
            }
            return argv[++i];
        };

        if (arg == "-h" || arg == "--help") {
            std::cout << "Uso: " << (argc > 0 ? argv[0] : "pso_bench")
                      << " [--function rastrigin] [--particles 20000] [--dim 200]"
                      << " [--iters 20] [--reps 3] [--output benchmark.csv]\n";
            std::exit(0);
        } else if (arg == "--function") {
            opts.functionName = nextVal(arg);
        } else if (arg == "--particles") {
            opts.particles = parsePositiveSize(nextVal(arg), arg);
        } else if (arg == "--dim") {
            opts.dim = parsePositiveSize(nextVal(arg), arg);
        } else if (arg == "--iters") {
            opts.iters = parsePositiveSize(nextVal(arg), arg);
        } else if (arg == "--reps") {
            opts.reps = parsePositiveSize(nextVal(arg), arg);
        } else if (arg == "--output") {
            opts.outputCsv = nextVal(arg);
        } else {
            throw pso::ConfigParseException(0, "Argumento desconocido en benchmark: '" + arg + "'");
        }
    }
    return opts;
}

double computeMedian(std::vector<double> values) {
    std::sort(values.begin(), values.end());
    const std::size_t n = values.size();
    if (n % 2 == 1) {
        return values[n / 2];
    }
    return 0.5 * (values[n / 2 - 1] + values[n / 2]);
}

double computeStdDev(const std::vector<double>& values) {
    if (values.size() <= 1) {
        return 0.0;
    }
    const double sum = std::accumulate(values.begin(), values.end(), 0.0);
    const double mean = sum / static_cast<double>(values.size());
    double sqDiffSum = 0.0;
    for (double v : values) {
        const double d = v - mean;
        sqDiffSum += d * d;
    }
    return std::sqrt(sqDiffSum / static_cast<double>(values.size() - 1));
}

template <typename OptimizerT>
BenchRow measureConfiguration(const pso::ObjectiveFunction& fn,
                              const pso::PSOConfig& cfg,
                              std::size_t reps,
                              const std::string& modeLabel) {
    OptimizerT optimizer;
    std::vector<double> samples;
    samples.reserve(reps);
    double lastFitness = 0.0;

    // 1 corrida de calentamiento (descartada) + 'reps' corridas medidas
    for (std::size_t r = 0; r <= reps; ++r) {
        const auto t0 = std::chrono::steady_clock::now();
        const pso::Result res = optimizer.run(fn, cfg);
        const auto t1 = std::chrono::steady_clock::now();
        const double elapsed = std::chrono::duration<double>(t1 - t0).count();

        lastFitness = res.bestFitness;
        if (r > 0) {
            samples.push_back(elapsed);
        }
    }

    BenchRow row;
    row.mode = modeLabel;
    row.threads = cfg.numThreads;
    row.medianSeconds = computeMedian(samples);
    row.stddevSeconds = computeStdDev(samples);
    row.bestFitness = lastFitness;
    return row;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const BenchOptions opts = parseBenchArgs(argc, argv);
        const std::unique_ptr<pso::ObjectiveFunction> fn =
            pso::FunctionFactory::create(opts.functionName);

        pso::PSOConfig baseCfg;
        baseCfg.functionName = opts.functionName;
        baseCfg.numParticles = opts.particles;
        baseCfg.dimensions = opts.dim;
        baseCfg.maxIterations = opts.iters;
        baseCfg.numThreads = 1;
        baseCfg.seed = 42;
        baseCfg.topology = "global";
        baseCfg.validate();

        std::cout << "=== Benchmark PSO ===\n"
                  << "  Funcion       : " << opts.functionName << "\n"
                  << "  Particulas    : " << opts.particles << "\n"
                  << "  Dimensiones   : " << opts.dim << "\n"
                  << "  Iteraciones   : " << opts.iters << "\n"
                  << "  Repeticiones  : " << opts.reps << " (+ 1 calentamiento descartado)\n"
                  << "  Salida CSV    : " << opts.outputCsv << "\n\n"
                  << "Ejecutando mediciones...\n";

        std::vector<BenchRow> rows;

        // Linea base secuencial
        BenchRow seqRow = measureConfiguration<pso::SequentialPSO>(*fn, baseCfg, opts.reps, "Sequential");
        seqRow.speedup = 1.0;
        seqRow.efficiency = 1.0;
        rows.push_back(seqRow);

        const std::vector<std::size_t> threadCounts = {1, 2, 4, 8};
        for (std::size_t threads : threadCounts) {
            pso::PSOConfig parCfg = baseCfg;
            parCfg.numThreads = threads;

            BenchRow parRow = measureConfiguration<pso::ParallelPSO>(*fn, parCfg, opts.reps, "Parallel");
            parRow.speedup = (parRow.medianSeconds > 0.0)
                                 ? (seqRow.medianSeconds / parRow.medianSeconds)
                                 : 0.0;
            parRow.efficiency = parRow.speedup / static_cast<double>(threads);
            rows.push_back(parRow);
        }

        // Impresion de tabla en consola
        std::cout << "\n"
                  << std::left << std::setw(12) << "Modo"
                  << std::right << std::setw(8) << "Hilos"
                  << std::setw(14) << "Mediana (s)"
                  << std::setw(14) << "StdDev (s)"
                  << std::setw(11) << "Speedup"
                  << std::setw(13) << "Eficiencia"
                  << std::setw(16) << "BestFitness" << "\n"
                  << std::string(88, '-') << "\n";

        for (const BenchRow& row : rows) {
            std::cout << std::left << std::setw(12) << row.mode
                      << std::right << std::setw(8) << row.threads
                      << std::fixed << std::setprecision(4) << std::setw(14) << row.medianSeconds
                      << std::setw(14) << row.stddevSeconds
                      << std::setprecision(2) << std::setw(10) << row.speedup << "x"
                      << std::setw(12) << (row.efficiency * 100.0) << "%"
                      << std::scientific << std::setprecision(4) << std::setw(16) << row.bestFitness
                      << "\n";
        }

        // Guardar CSV
        std::ofstream csv(opts.outputCsv, std::ios::trunc);
        if (!csv.is_open()) {
            throw pso::IOException("No se pudo crear el archivo CSV '" + opts.outputCsv + "'");
        }
        csv << "mode,threads,particles,dim,iters,reps,median_s,stddev_s,speedup,efficiency,best_fitness\n";
        for (const BenchRow& row : rows) {
            csv << row.mode << ","
                << row.threads << ","
                << opts.particles << ","
                << opts.dim << ","
                << opts.iters << ","
                << opts.reps << ","
                << std::fixed << std::setprecision(6) << row.medianSeconds << ","
                << row.stddevSeconds << ","
                << std::setprecision(4) << row.speedup << ","
                << row.efficiency << ","
                << std::scientific << std::setprecision(8) << row.bestFitness << "\n";
        }
        csv.flush();
        if (!csv.good()) {
            throw pso::IOException("Error al escribir datos en '" + opts.outputCsv + "'");
        }

        std::cout << "\nArchivo guardado correctamente en: " << opts.outputCsv << "\n";
        return 0;
    } catch (const pso::PSOException& ex) {
        std::cerr << "[Error benchmark] " << ex.what() << "\n";
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "[Error inesperado] " << ex.what() << "\n";
        return 2;
    }
}
