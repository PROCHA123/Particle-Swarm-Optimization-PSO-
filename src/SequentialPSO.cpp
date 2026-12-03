/**
 * @file SequentialPSO.cpp
 * @brief Implementacion del algoritmo Particle Swarm Optimization secuencial sincrono.
 *
 * QUE hace: Ejecuta el ciclo iterativo de actualizacion de velocidad, posicion, evaluacion
 *           y actualizacion de pbest/gbest usando un unico hilo.
 * POR QUE existe: Sirve como linea base exacta para validar convergencia y calcular el
 *                 speedup de ParallelPSO (T_seq / T_par).
 * REQUISITO: POO y polimorfismo + Modelo sincrono reproducible.
 * RESPONSABLE: Integrante A.
 */

#include "pso/core/Optimizer.hpp"
#include "pso/errors/Exceptions.hpp"
#include "pso/topology/Topology.hpp"

#include <chrono>
#include <memory>

namespace pso {

Result SequentialPSO::run(const ObjectiveFunction& function, const PSOConfig& config) {
    config.validate();
    Swarm swarm(config, function);
    return runFromSwarm(function, config, swarm, 0);
}

Result SequentialPSO::runFromSwarm(const ObjectiveFunction& function,
                                   const PSOConfig& config,
                                   Swarm& swarm,
                                   std::size_t startIteration) {
    config.validate();
    if (swarm.size() != config.numParticles) {
        throw InvalidParameterException(
            "SequentialPSO::runFromSwarm: el tamanio del enjambre no coincide con config.numParticles");
    }

    const auto startTime = std::chrono::steady_clock::now();
    const auto domain = function.bounds();
    const std::unique_ptr<Topology> topology = TopologyFactory::create(config.topology);

    Result result;
    result.iterationsCompleted = startIteration;
    result.convergenceHistory.reserve(
        config.maxIterations > startIteration ? config.maxIterations - startIteration : 0);

    for (std::size_t iter = startIteration; iter < config.maxIterations; ++iter) {
        // Fase 1 (solo lectura sobre pbest/gbest de la iteracion anterior):
        // cada particula consulta la mejor posicion de su vecindad, mueve x/v y evalua f(x).
        for (std::size_t i = 0; i < swarm.size(); ++i) {
            const Vec<double>& socialBest = topology->bestNeighborPosition(swarm, i);
            swarm.particle(i).step(socialBest, config, domain.first, domain.second, function);
        }

        // Fase 2 (sincronizacion): actualizamos los mejores personales y el mejor global
        // despues de que todas las particulas completaron su paso, manteniendo modelo sincrono.
        for (std::size_t i = 0; i < swarm.size(); ++i) {
            swarm.particle(i).commitPersonalBest();
        }
        swarm.addEvaluations(swarm.size());
        swarm.updateGlobalBest();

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
    result.totalEvaluations = swarm.totalEvaluations();

    return result;
}

} // namespace pso
