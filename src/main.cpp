/**
 * @file main.cpp
 * @brief Aplicacion de consola pso_app para ejecutar, inspeccionar y reanudar corridas PSO.
 *
 * QUE hace: Procesa argumentos CLI y archivos .cfg, ejecuta SequentialPSO o ParallelPSO,
 *           imprime configuracion/progreso/resultado, guarda logs binarios (PSO1),
 *           guarda/reanuda checkpoints (PSOC) y consulta registros aleatorios del log.
 * POR QUE existe: Provee la interfaz de usuario final sobre la biblioteca pso_lib,
 *                 demostrando manejo robusto de excepciones sin abortar ante errores.
 * REQUISITO: CLI completa + Manejo de excepciones en main() + Uso de RingBuffer y timeIt.
 * RESPONSABLE: Integrante D (CLI / Integracion).
 */

#include "pso/core/Optimizer.hpp"
#include "pso/core/PSOConfig.hpp"
#include "pso/core/Result.hpp"
#include "pso/core/Swarm.hpp"
#include "pso/errors/Exceptions.hpp"
#include "pso/functions/FunctionFactory.hpp"
#include "pso/io/Checkpoint.hpp"
#include "pso/io/ConfigParser.hpp"
#include "pso/io/ResultLog.hpp"
#include "pso/util/RingBuffer.hpp"
#include "pso/util/Timer.hpp"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <memory>
#include <utility>

namespace {

int handleReadLog(const pso::CliOptions& options) {
    const pso::ResultLog log = pso::ResultLog::openForRead(options.readLogPath);
    const auto& hdr = log.header();

    std::cout << "=== Encabezado ResultLog ===\n"
              << "  Archivo    : " << options.readLogPath << "\n"
              << "  Version    : " << hdr.version << "\n"
              << "  Dimension  : " << hdr.dim << "\n"
              << "  Particulas : " << hdr.nParticles << "\n"
              << "  Registros  : " << hdr.nRecords << "\n";

    if (options.hasRecordIndex) {
        const pso::LogRecord rec = log.readRecord(options.recordIndex);
        std::cout << "\n=== Registro #" << options.recordIndex << " ===\n"
                  << "  Iteracion    : " << rec.iter << "\n"
                  << "  gbestFitness : " << std::scientific << std::setprecision(6)
                  << rec.gbestFitness << "\n"
                  << "  gbestPos     : " << rec.gbestPos << "\n";
    } else if (hdr.nRecords > 0) {
        const pso::LogRecord first = log.readRecord(0);
        const pso::LogRecord last = log.readRecord(hdr.nRecords - 1);
        std::cout << "\n  Primer registro -> iter=" << first.iter
                  << ", fitness=" << std::scientific << std::setprecision(6) << first.gbestFitness << "\n"
                  << "  Ultimo registro -> iter=" << last.iter
                  << ", fitness=" << last.gbestFitness << "\n";
    }

    return 0;
}

int runOptimization(const pso::CliOptions& options) {
    pso::PSOConfig config = options.config;
    std::unique_ptr<pso::Swarm> resumedSwarm;
    std::size_t startIter = 0;

    if (!options.resumePath.empty()) {
        pso::CheckpointData ckpt = pso::Checkpoint::load(options.resumePath);
        config = ckpt.config;
        if (options.hasItersOverride) {
            config.maxIterations = options.config.maxIterations;
        }
        startIter = ckpt.nextIteration;
        resumedSwarm = std::make_unique<pso::Swarm>(std::move(ckpt.swarm));
        std::cout << "Reanudando desde checkpoint '" << options.resumePath
                  << "' en iteracion " << startIter << "\n\n";
    }

    config.validate();
    const std::unique_ptr<pso::ObjectiveFunction> fn = pso::FunctionFactory::create(config.functionName);

    // Impresion de configuracion mediante operator<<
    std::cout << config << "\n";

    std::unique_ptr<pso::ResultLog> logWriter;
    if (!config.logFile.empty()) {
        logWriter = std::make_unique<pso::ResultLog>(
            pso::ResultLog::create(config.logFile,
                                   static_cast<std::uint32_t>(config.dimensions),
                                   static_cast<std::uint32_t>(config.numParticles)));
    }

    // RingBuffer mantiene una ventana acotada con el historial reciente de convergencia.
    pso::RingBuffer<double> recentFitness(10);

    auto progressCallback = [&](std::size_t iter,
                                double gbestFitness,
                                const pso::Vec<double>& gbestPos,
                                const pso::Swarm& /*swarm*/) {
        recentFitness.push(gbestFitness);
        if (logWriter) {
            logWriter->appendRecord(static_cast<std::uint32_t>(iter), gbestFitness, gbestPos);
        }
        if (config.logInterval > 0 && ((iter + 1) % config.logInterval == 0 || iter + 1 == config.maxIterations)) {
            std::cout << "  [Iter " << std::setw(5) << (iter + 1) << "/" << config.maxIterations
                      << "] gbestFitness = " << std::scientific << std::setprecision(6)
                      << gbestFitness << "\n";
        }
    };

    pso::Result result;
    std::unique_ptr<pso::Swarm> ownedSwarm;
    if (!resumedSwarm) {
        ownedSwarm = std::make_unique<pso::Swarm>(config, *fn);
    } else {
        ownedSwarm = std::move(resumedSwarm);
    }

    const double totalWallSeconds = pso::timeIt([&]() {
        if (config.numThreads == 1) {
            pso::SequentialPSO optimizer;
            optimizer.setIterationCallback(progressCallback);
            result = optimizer.runFromSwarm(*fn, config, *ownedSwarm, startIter);
        } else {
            pso::ParallelPSO optimizer;
            optimizer.setIterationCallback(progressCallback);
            result = optimizer.runFromSwarm(*fn, config, *ownedSwarm, startIter);
        }
    });

    if (logWriter) {
        logWriter->close();
    }

    if (!options.checkpointPath.empty()) {
        pso::Checkpoint::save(options.checkpointPath, config, *ownedSwarm, result.iterationsCompleted);
        std::cout << "\nCheckpoint guardado en: " << options.checkpointPath << "\n";
    }

    std::cout << "\n" << result;
    std::cout << "  Tiempo total wall-clock (incl. init/log): "
              << std::fixed << std::setprecision(4) << totalWallSeconds << " s\n";

    if (!recentFitness.empty()) {
        std::cout << "  Ventana reciente (RingBuffer): " << recentFitness << "\n";
    }

    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const pso::CliOptions options = pso::ConfigParser::parseArgs(argc, argv);

        if (options.showHelp) {
            std::cout << pso::ConfigParser::usageText(argc > 0 ? argv[0] : "pso_app");
            return 0;
        }

        if (options.readLogMode) {
            return handleReadLog(options);
        }

        return runOptimization(options);
    } catch (const pso::ConfigParseException& ex) {
        std::cerr << "[Error de configuracion] " << ex.what() << "\n";
        return 2;
    } catch (const pso::InvalidParameterException& ex) {
        std::cerr << "[Parametro invalido] " << ex.what() << "\n";
        return 3;
    } catch (const pso::DimensionMismatchException& ex) {
        std::cerr << "[Dimension incompatible] " << ex.what() << "\n";
        return 4;
    } catch (const pso::UnknownFunctionException& ex) {
        std::cerr << "[Funcion desconocida] " << ex.what() << "\n";
        return 5;
    } catch (const pso::FileFormatException& ex) {
        std::cerr << "[Formato de archivo invalido] " << ex.what() << "\n";
        return 6;
    } catch (const pso::IOException& ex) {
        std::cerr << "[Error de E/S] " << ex.what() << "\n";
        return 7;
    } catch (const pso::PSOException& ex) {
        std::cerr << "[Error PSO] " << ex.what() << "\n";
        return 8;
    } catch (const std::exception& ex) {
        std::cerr << "[Error inesperado] " << ex.what() << "\n";
        return 9;
    }
}
