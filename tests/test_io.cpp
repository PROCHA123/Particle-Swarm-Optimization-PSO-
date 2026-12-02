/**
 * @file test_io.cpp
 * @brief Pruebas unitarias para RingBuffer, Timer, ResultLog, Checkpoint y ConfigParser.
 *
 * QUE hace: Verifica escritura y lectura aleatoria en ResultLog ("PSO1"), deteccion de
 *           magic number corrupto, guardado/reanudacion exacta con Checkpoint ("PSOC"),
 *           parseo de archivos clave=valor con reporte de linea en ConfigParseException,
 *           RingBuffer de capacidad fija y timeIt().
 * POR QUE existe: Asegura la integridad de los formatos binarios y de configuracion
 *                 antes de usar la CLI en corridas reales.
 * REQUISITO: Pruebas de IO (Fase 4).
 * RESPONSABLE: Integrante D.
 */

#include "TestMacros.hpp"
#include "pso/core/Optimizer.hpp"
#include "pso/core/PSOConfig.hpp"
#include "pso/core/Swarm.hpp"
#include "pso/errors/Exceptions.hpp"
#include "pso/functions/FunctionFactory.hpp"
#include "pso/io/Checkpoint.hpp"
#include "pso/io/ConfigParser.hpp"
#include "pso/io/ResultLog.hpp"
#include "pso/util/RingBuffer.hpp"
#include "pso/util/Timer.hpp"

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace pso::tests {

namespace {

std::filesystem::path tempFilePath(const std::string& filename) {
    return std::filesystem::temp_directory_path() / ("pso_test_" + filename);
}

void testRingBufferAndTimer() {
    PSO_ASSERT_THROWS(RingBuffer<double>(0), InvalidParameterException);

    RingBuffer<int> rb(3);
    PSO_ASSERT(rb.empty());
    PSO_ASSERT(rb.capacity() == 3);

    rb.push(10);
    rb.push(20);
    rb.push(30);
    PSO_ASSERT(rb.full());
    PSO_ASSERT(rb.size() == 3);
    PSO_ASSERT(rb.latest() == 30);

    // Al insertar 40 y 50 deben sobrescribirse 10 y 20, quedando [30, 40, 50]
    rb.push(40);
    rb.push(50);
    PSO_ASSERT(rb.size() == 3);
    PSO_ASSERT(rb[0] == 30 && rb[1] == 40 && rb[2] == 50);
    PSO_ASSERT_THROWS(rb[3], InvalidParameterException);

    const std::vector<int> vec = rb.toVector();
    PSO_ASSERT(vec.size() == 3 && vec[0] == 30 && vec[2] == 50);

    std::ostringstream oss;
    oss << rb;
    PSO_ASSERT(oss.str() == "[30, 40, 50]");

    const double elapsed = timeIt([]() {
        volatile double acc = 0.0;
        for (int i = 0; i < 10000; ++i) {
            acc += std::sin(static_cast<double>(i));
        }
        (void)acc;
    });
    PSO_ASSERT(elapsed >= 0.0);
}

void testResultLogWriteRandomReadAndCorruption() {
    const std::filesystem::path logPath = tempFilePath("run_log.bin");
    const std::filesystem::path badPath = tempFilePath("bad_magic.bin");
    std::filesystem::remove(logPath);
    std::filesystem::remove(badPath);

    {
        ResultLog writer = ResultLog::create(logPath.string(), 3, 25);
        writer.appendRecord(0, 12.5, Vec<double>{1.0, 2.0, 3.0});
        writer.appendRecord(1, 5.25, Vec<double>{0.5, -0.5, 1.5});
        writer.appendRecord(2, 0.125, Vec<double>{0.1, 0.2, -0.3});
        PSO_ASSERT_THROWS(writer.appendRecord(3, 0.0, Vec<double>{1.0, 2.0}),
                          DimensionMismatchException);
        writer.close();
    }

    {
        const ResultLog reader = ResultLog::openForRead(logPath.string());
        PSO_ASSERT(reader.header().version == 1);
        PSO_ASSERT(reader.header().dim == 3);
        PSO_ASSERT(reader.header().nParticles == 25);
        PSO_ASSERT(reader.recordCount() == 3);

        // Acceso aleatorio fuera de orden con seekg()
        const LogRecord r2 = reader.readRecord(2);
        PSO_ASSERT(r2.iter == 2);
        PSO_ASSERT(std::abs(r2.gbestFitness - 0.125) < 1e-12);
        PSO_ASSERT((r2.gbestPos == Vec<double>{0.1, 0.2, -0.3}));

        const LogRecord r0 = reader.readRecord(0);
        PSO_ASSERT(r0.iter == 0);
        PSO_ASSERT(std::abs(r0.gbestFitness - 12.5) < 1e-12);
        PSO_ASSERT((r0.gbestPos == Vec<double>{1.0, 2.0, 3.0}));

        const LogRecord r1 = reader.readRecord(1);
        PSO_ASSERT(r1.iter == 1);
        PSO_ASSERT((r1.gbestPos == Vec<double>{0.5, -0.5, 1.5}));

        PSO_ASSERT_THROWS(reader.readRecord(3), InvalidParameterException);
    }

    // Archivo inexistente -> IOException
    PSO_ASSERT_THROWS(ResultLog::openForRead(tempFilePath("no_existe_12345.bin").string()),
                      IOException);

    // Magic number corrupto -> FileFormatException
    {
        std::ofstream badOut(badPath, std::ios::binary | std::ios::trunc);
        const char badData[20] = {'B', 'A', 'D', '!', 1, 0, 0, 0, 3, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0};
        badOut.write(badData, 20);
    }
    PSO_ASSERT_THROWS(ResultLog::openForRead(badPath.string()), FileFormatException);

    std::filesystem::remove(logPath);
    std::filesystem::remove(badPath);
}

void testCheckpointSaveAndExactResume() {
    const std::filesystem::path ckptPath = tempFilePath("swarm.ckpt");
    const std::filesystem::path badCkptPath = tempFilePath("bad_swarm.ckpt");
    std::filesystem::remove(ckptPath);
    std::filesystem::remove(badCkptPath);

    const auto rastrigin = FunctionFactory::create("rastrigin");

    // Corrida continua de 60 iteraciones
    PSOConfig fullCfg;
    fullCfg.functionName = "rastrigin";
    fullCfg.numParticles = 50;
    fullCfg.dimensions = 6;
    fullCfg.maxIterations = 60;
    fullCfg.numThreads = 2;
    fullCfg.seed = 31415;
    fullCfg.topology = "global";

    ParallelPSO fullOpt;
    const Result fullResult = fullOpt.run(*rastrigin, fullCfg);

    // Corrida partida: 25 iteraciones -> guardar checkpoint -> cargar -> reanudar hasta 60
    {
        PSOConfig partCfg = fullCfg;
        partCfg.maxIterations = 25;
        Swarm swarm(partCfg, *rastrigin);
        ParallelPSO partOpt;
        const Result partRes = partOpt.runFromSwarm(*rastrigin, partCfg, swarm, 0);
        PSO_ASSERT(partRes.iterationsCompleted == 25);

        partCfg.maxIterations = 60;
        Checkpoint::save(ckptPath.string(), partCfg, swarm, 25);
    }

    CheckpointData loaded = Checkpoint::load(ckptPath.string());
    PSO_ASSERT(loaded.nextIteration == 25);
    PSO_ASSERT(loaded.config.maxIterations == 60);

    ParallelPSO resumedOpt;
    const Result resumedResult = resumedOpt.runFromSwarm(
        *rastrigin, loaded.config, loaded.swarm, loaded.nextIteration);

    PSO_ASSERT(resumedResult.bestFitness == fullResult.bestFitness);
    PSO_ASSERT(resumedResult.bestPosition == fullResult.bestPosition);
    PSO_ASSERT(resumedResult.iterationsCompleted == fullResult.iterationsCompleted);
    PSO_ASSERT(resumedResult.totalEvaluations == fullResult.totalEvaluations);

    // Verifica deteccion de magic corrupto en Checkpoint
    {
        std::ofstream badOut(badCkptPath, std::ios::binary | std::ios::trunc);
        const char garbage[64] = {'X', 'X', 'X', 'X'};
        badOut.write(garbage, sizeof(garbage));
    }
    PSO_ASSERT_THROWS(Checkpoint::load(badCkptPath.string()), FileFormatException);

    std::filesystem::remove(ckptPath);
    std::filesystem::remove(badCkptPath);
}

void testConfigParserFileAndCli() {
    const std::filesystem::path goodCfgPath = tempFilePath("good.cfg");
    const std::filesystem::path badCfgPath = tempFilePath("bad.cfg");
    std::filesystem::remove(goodCfgPath);
    std::filesystem::remove(badCfgPath);

    {
        std::ofstream out(goodCfgPath);
        out << "# Comentario\n"
            << "function = sphere\n"
            << "particles = 120\n"
            << "dim = 8\n"
            << "iters = 250\n"
            << "w = 0.7\n"
            << "c1 = 1.4\n"
            << "c2 = 1.6\n"
            << "threads = 4\n"
            << "seed = 999\n"
            << "topology = ring\n";
    }

    PSOConfig cfg;
    ConfigParser::parseFile(goodCfgPath.string(), cfg);
    PSO_ASSERT(cfg.functionName == "sphere");
    PSO_ASSERT(cfg.numParticles == 120);
    PSO_ASSERT(cfg.dimensions == 8);
    PSO_ASSERT(cfg.maxIterations == 250);
    PSO_ASSERT(cfg.numThreads == 4);
    PSO_ASSERT(cfg.seed == 999);
    PSO_ASSERT(cfg.topology == "ring");

    // Archivo con error en linea 3 debe reportar line() == 3
    {
        std::ofstream out(badCfgPath);
        out << "function = rastrigin\n"
            << "# linea comentada\n"
            << "particles = no_es_numero\n";
    }
    try {
        PSOConfig tmp;
        ConfigParser::parseFile(badCfgPath.string(), tmp);
        PSO_ASSERT(false);
    } catch (const ConfigParseException& ex) {
        PSO_ASSERT(ex.line() == 3);
    }

    // CLI override sobre --config
    std::string cfgStr = goodCfgPath.string();
    char arg0[] = "pso_app";
    char arg1[] = "--config";
    char arg2[512];
    std::snprintf(arg2, sizeof(arg2), "%s", cfgStr.c_str());
    char arg3[] = "--threads";
    char arg4[] = "2";
    char* argv[] = {arg0, arg1, arg2, arg3, arg4};
    const CliOptions cli = ConfigParser::parseArgs(5, argv);
    PSO_ASSERT(cli.config.functionName == "sphere");
    PSO_ASSERT(cli.config.numThreads == 2);

    // Flag invalido en CLI -> ConfigParseException
    char badFlag[] = "--flag-inexistente";
    char* badArgv[] = {arg0, badFlag};
    PSO_ASSERT_THROWS(ConfigParser::parseArgs(2, badArgv), ConfigParseException);

    std::filesystem::remove(goodCfgPath);
    std::filesystem::remove(badCfgPath);
}

} // namespace

void runIoTests() {
    testRingBufferAndTimer();
    testResultLogWriteRandomReadAndCorruption();
    testCheckpointSaveAndExactResume();
    testConfigParserFileAndCli();
    std::cout << "[OK] test_io: todas las pruebas pasaron.\n";
}

} // namespace pso::tests
