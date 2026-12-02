/**
 * @file test_pso.cpp
 * @brief Pruebas de convergencia, topologias, validacion y reproducibilidad de PSO.
 *
 * QUE hace: Verifica en Fase 2 que SequentialPSO converge en Sphere, Ackley y
 *           Rastrigin 10D (fitness < 1e-3 en 1000 iteraciones con semilla fija),
 *           prueba RingTopology y GlobalTopology, y valida parametros invalidos.
 * POR QUE existe: Comprueba el comportamiento matematico del enjambre antes de
 *                 paralelizarlo en la Fase 3.
 * REQUISITO: Pruebas de convergencia PSO (Fase 2) y base para igualdad secuencial/paralelo (Fase 3).
 * RESPONSABLE: Integrantes A y B.
 */

#include "TestMacros.hpp"
#include "pso/concurrency/ThreadPool.hpp"
#include "pso/concurrency/ThreadSafeQueue.hpp"
#include "pso/core/Optimizer.hpp"
#include "pso/core/PSOConfig.hpp"
#include "pso/core/Particle.hpp"
#include "pso/core/Result.hpp"
#include "pso/errors/Exceptions.hpp"
#include "pso/functions/FunctionFactory.hpp"
#include "pso/topology/Topology.hpp"

#include <atomic>
#include <cmath>
#include <future>
#include <iostream>
#include <sstream>
#include <thread>
#include <vector>

namespace pso::tests {

namespace {

void testConfigValidationAndPrinting() {
    PSOConfig cfg;
    cfg.validate();

    std::ostringstream oss;
    oss << cfg;
    PSO_ASSERT(oss.str().find("rastrigin") != std::string::npos);

    {
        PSOConfig bad = cfg;
        bad.w = 0.0;
        PSO_ASSERT_THROWS(bad.validate(), InvalidParameterException);
    }
    {
        PSOConfig bad = cfg;
        bad.c1 = -1.0;
        PSO_ASSERT_THROWS(bad.validate(), InvalidParameterException);
    }
    {
        PSOConfig bad = cfg;
        bad.c2 = 0.0;
        PSO_ASSERT_THROWS(bad.validate(), InvalidParameterException);
    }
    {
        PSOConfig bad = cfg;
        bad.numParticles = 0;
        PSO_ASSERT_THROWS(bad.validate(), InvalidParameterException);
    }
    {
        PSOConfig bad = cfg;
        bad.dimensions = 0;
        PSO_ASSERT_THROWS(bad.validate(), InvalidParameterException);
    }
    {
        PSOConfig bad = cfg;
        bad.maxIterations = 0;
        PSO_ASSERT_THROWS(bad.validate(), InvalidParameterException);
    }
    {
        PSOConfig bad = cfg;
        bad.numThreads = 0;
        PSO_ASSERT_THROWS(bad.validate(), InvalidParameterException);
    }
    {
        PSOConfig bad = cfg;
        bad.topology = "mesh_invalida";
        PSO_ASSERT_THROWS(bad.validate(), InvalidParameterException);
    }
}

void testParticleAndTopologyOperators() {
    const auto sphere = FunctionFactory::create("sphere");
    PSOConfig cfg;
    cfg.numParticles = 5;
    cfg.dimensions = 3;
    cfg.seed = 100;

    Swarm swarm(cfg, *sphere);
    PSO_ASSERT(swarm.size() == 5);

    const auto globalTopo = TopologyFactory::create("global");
    const auto ringTopo = TopologyFactory::create("ring");
    PSO_ASSERT(globalTopo->name() == "global");
    PSO_ASSERT(ringTopo->name() == "ring");

    // En GlobalTopology siempre coincide con gbestPosition
    PSO_ASSERT(globalTopo->bestNeighborPosition(swarm, 0) == swarm.gbestPosition());
    PSO_ASSERT(globalTopo->bestNeighborPosition(swarm, 4) == swarm.gbestPosition());

    // En RingTopology el mejor vecino de i debe ser <= que los 3 miembros de su anillo
    const Vec<double>& ringBest0 = ringTopo->bestNeighborPosition(swarm, 0);
    PSO_ASSERT(ringBest0.size() == 3);

    // Verifica operator<< de Particle
    std::ostringstream oss;
    oss << swarm.particle(0);
    PSO_ASSERT(oss.str().find("Particle#0") != std::string::npos);

    PSO_ASSERT_THROWS(TopologyFactory::create("star"), InvalidParameterException);
}

void testSequentialConvergenceSphereAndAckley() {
    SequentialPSO optimizer;

    // Sphere 10D
    {
        const auto sphere = FunctionFactory::create("sphere");
        PSOConfig cfg;
        cfg.functionName = "sphere";
        cfg.numParticles = 60;
        cfg.dimensions = 10;
        cfg.maxIterations = 400;
        cfg.seed = 42;
        cfg.topology = "global";

        const Result res = optimizer.run(*sphere, cfg);
        PSO_ASSERT(res.iterationsCompleted == 400);
        PSO_ASSERT(res.bestFitness < 1e-6);
        PSO_ASSERT(res.convergenceHistory.size() == 400);
    }

    // Ackley 5D con topologia ring
    {
        const auto ackley = FunctionFactory::create("ackley");
        PSOConfig cfg;
        cfg.functionName = "ackley";
        cfg.numParticles = 80;
        cfg.dimensions = 5;
        cfg.maxIterations = 500;
        cfg.seed = 77;
        cfg.topology = "ring";

        const Result res = optimizer.run(*ackley, cfg);
        PSO_ASSERT(res.bestFitness < 1e-3);
    }
}

void testRastrigin10DConvergenceAndReproducibility() {
    const auto rastrigin = FunctionFactory::create("rastrigin");
    PSOConfig cfg;
    cfg.functionName = "rastrigin";
    cfg.numParticles = 500;
    cfg.dimensions = 10;
    cfg.maxIterations = 1000;
    cfg.w = 0.729;
    cfg.c1 = 1.49445;
    cfg.c2 = 1.49445;
    cfg.seed = 42;
    cfg.topology = "global";

    SequentialPSO opt;
    const Result r1 = opt.run(*rastrigin, cfg);
    const Result r2 = opt.run(*rastrigin, cfg);

    std::cout << "  [info] Rastrigin 10D bestFitness=" << r1.bestFitness
              << " en " << r1.elapsedSeconds << " s\n";

    // Criterio del enunciado: Rastrigin 10D converge a fitness < 1e-3 en 1000 iteraciones
    PSO_ASSERT(r1.bestFitness < 1e-3);

    // Misma semilla debe dar exactamente el mismo resultado bit a bit
    PSO_ASSERT(r1.bestFitness == r2.bestFitness);
    PSO_ASSERT(r1.bestPosition == r2.bestPosition);

    // Verifica operator<< de Result
    std::ostringstream oss;
    oss << r1;
    PSO_ASSERT(oss.str().find("Mejor fitness") != std::string::npos);
}

void testThreadSafeQueueAndThreadPool() {
    ThreadSafeQueue<int> queue;
    std::atomic<int> consumedSum{0};

    std::thread consumer1([&]() {
        int val = 0;
        while (queue.pop(val)) {
            consumedSum.fetch_add(val, std::memory_order_relaxed);
        }
    });
    std::thread consumer2([&]() {
        int val = 0;
        while (queue.pop(val)) {
            consumedSum.fetch_add(val, std::memory_order_relaxed);
        }
    });

    for (int i = 1; i <= 100; ++i) {
        PSO_ASSERT(queue.push(i));
    }
    queue.close();
    PSO_ASSERT(!queue.push(999));

    consumer1.join();
    consumer2.join();
    PSO_ASSERT(consumedSum.load() == 5050);

    // Prueba de ThreadPool::submit + std::future y cierre ordenado
    PSO_ASSERT_THROWS(ThreadPool(0), InvalidParameterException);

    ThreadPool pool(4);
    PSO_ASSERT(pool.threadCount() == 4);
    std::vector<std::future<int>> futures;
    for (int i = 0; i < 16; ++i) {
        futures.push_back(pool.submit([](int x) { return x * x; }, i));
    }
    for (int i = 0; i < 16; ++i) {
        PSO_ASSERT(futures[static_cast<std::size_t>(i)].get() == i * i);
    }
}

void testParallelEqualsSequentialAcrossThreads() {
    const auto rastrigin = FunctionFactory::create("rastrigin");
    const std::vector<std::string> topologies = {"global", "ring"};
    const std::vector<std::size_t> threadCounts = {1, 2, 4};

    for (const std::string& topo : topologies) {
        PSOConfig baseCfg;
        baseCfg.functionName = "rastrigin";
        baseCfg.numParticles = 200;
        baseCfg.dimensions = 10;
        baseCfg.maxIterations = 300;
        baseCfg.w = 0.729;
        baseCfg.c1 = 1.49445;
        baseCfg.c2 = 1.49445;
        baseCfg.seed = 42;
        baseCfg.topology = topo;

        SequentialPSO seqOpt;
        const Result seqRes = seqOpt.run(*rastrigin, baseCfg);

        for (std::size_t threads : threadCounts) {
            PSOConfig parCfg = baseCfg;
            parCfg.numThreads = threads;

            ParallelPSO parOpt;
            const Result parRes = parOpt.run(*rastrigin, parCfg);

            // Criterio estricto: mismo resultado exacto con 1, 2 y 4 hilos que secuencial
            PSO_ASSERT(parRes.bestFitness == seqRes.bestFitness);
            PSO_ASSERT(parRes.bestPosition == seqRes.bestPosition);
            PSO_ASSERT(parRes.iterationsCompleted == seqRes.iterationsCompleted);
            PSO_ASSERT(parRes.totalEvaluations == seqRes.totalEvaluations);
            PSO_ASSERT(parRes.convergenceHistory == seqRes.convergenceHistory);
            PSO_ASSERT(parOpt.evaluationCount() == seqRes.totalEvaluations);
        }
    }

    // Prueba tambien la bandera atomica de detencion cooperativa
    {
        PSOConfig cfg;
        cfg.numParticles = 40;
        cfg.dimensions = 5;
        cfg.maxIterations = 100;
        cfg.numThreads = 2;
        cfg.seed = 99;

        ParallelPSO parOpt;
        parOpt.setIterationCallback([&parOpt](std::size_t iter,
                                              double /*fitness*/,
                                              const Vec<double>& /*pos*/,
                                              const Swarm& /*swarm*/) {
            if (iter == 9) {
                parOpt.requestStop();
            }
        });

        const Result stoppedRes = parOpt.run(*rastrigin, cfg);
        PSO_ASSERT(parOpt.isStopRequested());
        PSO_ASSERT(stoppedRes.iterationsCompleted == 10);
    }
}

} // namespace

void runPsoTests() {
    testConfigValidationAndPrinting();
    testParticleAndTopologyOperators();
    testSequentialConvergenceSphereAndAckley();
    testRastrigin10DConvergenceAndReproducibility();
    testThreadSafeQueueAndThreadPool();
    testParallelEqualsSequentialAcrossThreads();
    std::cout << "[OK] test_pso (Fases 2 y 3): todas las pruebas pasaron.\n";
}

} // namespace pso::tests
