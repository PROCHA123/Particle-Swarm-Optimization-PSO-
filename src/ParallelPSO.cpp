/**
 * @file ParallelPSO.cpp
 * @brief Implementacion paralela, sincrona y determinista de PSO sobre ThreadPool.
 *
 * QUE hace: Ejecuta cada iteracion de PSO repartiendo las particulas en bloques entre N
 *           hilos trabajadores, sincroniza con std::future (barrera por iteracion) y
 *           combina los mejores locales por bloque bajo std::mutex para actualizar gbest.
 * POR QUE existe: Acelera cargas grandes (muchas particulas o dimensiones) conservando
 *                 EXACTAMENTE el mismo resultado numerico que SequentialPSO para 1, 2, 4, 8+ hilos.
 * REQUISITO: Multihilos (ThreadPool, barrera con futures, mutex para reducir mejores locales,
 *            std::atomic<bool> de paro, std::atomic<size_t> de evaluaciones, reproducibilidad).
 * RESPONSABLE: Integrante C (Concurrencia).
 */

#include "pso/core/Optimizer.hpp"
#include "pso/concurrency/ThreadPool.hpp"
#include "pso/errors/Exceptions.hpp"
#include "pso/topology/Topology.hpp"

#include <algorithm>
#include <chrono>
#include <future>
#include <memory>
#include <mutex>
#include <vector>

namespace pso {

namespace {

// Ejecuta 'blockFn(begin, end)' repartido en 'numBlocks' rangos contiguos y espera la barrera.
template <typename BlockFunc>
void parallelForBlocks(ThreadPool& pool,
                       std::size_t totalItems,
                       std::size_t numBlocks,
                       BlockFunc&& blockFn) {
    const std::size_t effectiveBlocks = std::max<std::size_t>(1, std::min(numBlocks, totalItems));
    const std::size_t baseSize = totalItems / effectiveBlocks;
    const std::size_t remainder = totalItems % effectiveBlocks;

    std::vector<std::future<void>> futures;
    futures.reserve(effectiveBlocks);

    std::size_t begin = 0;
    for (std::size_t b = 0; b < effectiveBlocks; ++b) {
        const std::size_t blockSize = baseSize + (b < remainder ? 1 : 0);
        const std::size_t end = begin + blockSize;
        futures.push_back(pool.submit([&blockFn, begin, end]() { blockFn(begin, end); }));
        begin = end;
    }

    // Barrera de sincronizacion: ningun hilo del algoritmo avanza a la siguiente fase
    // ni lee el nuevo gbest hasta que todos los bloques terminan (evita data races y
    // asegura modelo sincrono identico al secuencial).
    for (auto& future : futures) {
        future.get();
    }
}

// Combina el mejor indice de un bloque en el mejor indice global de la iteracion bajo mutex.
// Desempata por indice menor para coincidir bit a bit con std::min_element en Swarm.
void mergeBlockBestUnderMutex(const Swarm& swarm,
                              std::size_t blockBestIdx,
                              bool& hasIterBest,
                              std::size_t& iterBestIdx,
                              std::mutex& bestMutex) {
    std::lock_guard<std::mutex> lock(bestMutex);
    if (!hasIterBest) {
        iterBestIdx = blockBestIdx;
        hasIterBest = true;
        return;
    }
    const Particle& candidate = swarm.particle(blockBestIdx);
    const Particle& current = swarm.particle(iterBestIdx);
    if (candidate < current || (!(current < candidate) && blockBestIdx < iterBestIdx)) {
        iterBestIdx = blockBestIdx;
    }
}

} // namespace

Result ParallelPSO::run(const ObjectiveFunction& function, const PSOConfig& config) {
    config.validate();
    Swarm swarm(config, function);
    return runFromSwarm(function, config, swarm, 0);
}

Result ParallelPSO::runFromSwarm(const ObjectiveFunction& function,
                                 const PSOConfig& config,
                                 Swarm& swarm,
                                 std::size_t startIteration) {
    config.validate();
    if (swarm.size() != config.numParticles) {
        throw InvalidParameterException(
            "ParallelPSO::runFromSwarm: el tamanio del enjambre no coincide con config.numParticles");
    }

    const auto startTime = std::chrono::steady_clock::now();
    const auto domain = function.bounds();
    const std::unique_ptr<Topology> topology = TopologyFactory::create(config.topology);
    const bool isGlobalTopology = (topology->name() == "global");

    // Inicializamos el contador atomico con las evaluaciones iniciales del enjambre.
    evaluationCounter_.store(swarm.totalEvaluations(), std::memory_order_release);

    const std::size_t workerCount = std::max<std::size_t>(
        1, std::min(config.numThreads, swarm.size()));
    ThreadPool pool(workerCount);

    Result result;
    result.iterationsCompleted = startIteration;
    result.convergenceHistory.reserve(
        config.maxIterations > startIteration ? config.maxIterations - startIteration : 0);

    std::mutex bestMutex;

    for (std::size_t iter = startIteration; iter < config.maxIterations; ++iter) {
        // Lectura atomica de la bandera de paro cooperativo.
        if (stopRequested_.load(std::memory_order_acquire)) {
            break;
        }

        bool hasIterBest = false;
        std::size_t iterBestIdx = 0;

        if (isGlobalTopology) {
            // En GlobalTopology, bestNeighborPosition() solo lee swarm.gbestPosition(),
            // el cual permanece inmutable durante toda la barrera (cero carreras de datos).
            // Cada particula i solo modifica su propio objeto swarm.particle(i) y su RNG propio.
            parallelForBlocks(pool, swarm.size(), workerCount, [&](std::size_t begin, std::size_t end) {
                std::size_t blockBestIdx = begin;
                for (std::size_t i = begin; i < end; ++i) {
                    Particle& p = swarm.particle(i);
                    const Vec<double>& socialBest = topology->bestNeighborPosition(swarm, i);
                    p.step(socialBest, config, domain.first, domain.second, function);
                    p.commitPersonalBest();

                    if (p < swarm.particle(blockBestIdx)) {
                        blockBestIdx = i;
                    }
                }

                // Incremento atomico sin contencion excesiva (una actualizacion por bloque).
                evaluationCounter_.fetch_add(end - begin, std::memory_order_relaxed);

                // Posible condicion de carrera: multiples hilos actualizando el mejor candidato
                // global al terminar su bloque. Se evita protegiendo la reduccion con bestMutex.
                mergeBlockBestUnderMutex(swarm, blockBestIdx, hasIterBest, iterBestIdx, bestMutex);
            });
        } else {
            // En topologias vecinales (ej. RingTopology), los vecinos leen pbestPosition()
            // de otras particulas. Para evitar condicion de carrera si un hilo actualizara
            // pbest mientras otro vecino lo lee, dividimos en dos barreras:
            //   1) step() en paralelo (solo lectura sobre pbest de la iteracion previa)
            //   2) commitPersonalBest() + reduccion local bajo mutex.
            parallelForBlocks(pool, swarm.size(), workerCount, [&](std::size_t begin, std::size_t end) {
                for (std::size_t i = begin; i < end; ++i) {
                    const Vec<double>& socialBest = topology->bestNeighborPosition(swarm, i);
                    swarm.particle(i).step(socialBest, config, domain.first, domain.second, function);
                }
                evaluationCounter_.fetch_add(end - begin, std::memory_order_relaxed);
            });

            parallelForBlocks(pool, swarm.size(), workerCount, [&](std::size_t begin, std::size_t end) {
                std::size_t blockBestIdx = begin;
                for (std::size_t i = begin; i < end; ++i) {
                    Particle& p = swarm.particle(i);
                    p.commitPersonalBest();
                    if (p < swarm.particle(blockBestIdx)) {
                        blockBestIdx = i;
                    }
                }
                mergeBlockBestUnderMutex(swarm, blockBestIdx, hasIterBest, iterBestIdx, bestMutex);
            });
        }

        // Actualizacion de gbest fuera de los hilos trabajadores (un unico hilo tras la barrera).
        if (hasIterBest) {
            swarm.applyGlobalBestCandidate(iterBestIdx);
        }
        swarm.addEvaluations(swarm.size());

        result.convergenceHistory.push_back(swarm.gbestFitness());
        result.iterationsCompleted = iter + 1;

        if (callback_) {
            callback_(iter, swarm.gbestFitness(), swarm.gbestPosition(), swarm);
        }
    }

    const auto endTime = std::chrono::steady_clock::now();
    result.elapsedSeconds = std::chrono::duration<double>(endTime - startTime).count();
    result.bestPosition = swarm.gbestPosition();
    result.bestFitness = swarm.gbestFitness();
    result.totalEvaluations = evaluationCounter_.load(std::memory_order_acquire);

    return result;
}

} // namespace pso
