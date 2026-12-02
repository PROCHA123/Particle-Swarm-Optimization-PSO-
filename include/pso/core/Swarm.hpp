#pragma once

/**
 * @file Swarm.hpp
 * @brief Contenedor del enjambre completo de particulas y su mejor solucion global (gbest).
 *
 * QUE hace: Administra la coleccion de particulas (std::vector<Particle>), mantiene
 *           gbestPosition y gbestFitness, y contabiliza las evaluaciones realizadas.
 * POR QUE existe: Separa el estado del enjambre del algoritmo que lo evoluciona
 *                 (SequentialPSO / ParallelPSO) y facilita guardar checkpoints.
 * REQUISITO: Arquitectura modular + RAII con contenedores STL (cero new/delete sueltos).
 * RESPONSABLE: Integrante A.
 */

#include "pso/core/PSOConfig.hpp"
#include "pso/core/Particle.hpp"
#include "pso/core/Vec.hpp"
#include "pso/functions/ObjectiveFunction.hpp"

#include <cstddef>
#include <limits>
#include <vector>

namespace pso {

/**
 * @brief Enjambre de particulas para optimizacion PSO.
 */
class Swarm {
public:
    /**
     * @brief Crea e inicializa todas las particulas segun la configuracion y dominio de fn.
     * @param config Configuracion valida de PSO.
     * @param fn Funcion objetivo a minimizar.
     */
    Swarm(const PSOConfig& config, const ObjectiveFunction& fn);

    /**
     * @brief Construye un enjambre a partir de particulas restauradas (para Checkpoint).
     */
    Swarm(std::vector<Particle> particles,
          Vec<double> gbestPosition,
          double gbestFitness,
          std::size_t totalEvaluations);

    /**
     * @brief Recorre las particulas usando Particle::operator< y actualiza gbest si hay mejora.
     */
    void updateGlobalBest();

    /**
     * @brief Evalua si la particula en 'particleIndex' mejora gbest y lo actualiza.
     *
     * Util en ParallelPSO tras reducir por bloques los indices candidatos.
     */
    void applyGlobalBestCandidate(std::size_t particleIndex);

    std::size_t size() const noexcept { return particles_.size(); }
    Particle& particle(std::size_t index) { return particles_.at(index); }
    const Particle& particle(std::size_t index) const { return particles_.at(index); }

    std::vector<Particle>& particles() noexcept { return particles_; }
    const std::vector<Particle>& particles() const noexcept { return particles_; }

    const Vec<double>& gbestPosition() const noexcept { return gbestPosition_; }
    double gbestFitness() const noexcept { return gbestFitness_; }

    std::size_t totalEvaluations() const noexcept { return totalEvaluations_; }
    void addEvaluations(std::size_t count) noexcept { totalEvaluations_ += count; }

private:
    std::vector<Particle> particles_;
    Vec<double> gbestPosition_;
    double gbestFitness_ = std::numeric_limits<double>::infinity();
    std::size_t totalEvaluations_ = 0;
};

} // namespace pso
