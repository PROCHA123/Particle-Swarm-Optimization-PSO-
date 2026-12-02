/**
 * @file Swarm.cpp
 * @brief Implementacion del enjambre Swarm y la actualizacion del mejor global (gbest).
 *
 * QUE hace: Construye todas las particulas con std::vector<Particle>::emplace_back
 *           y determina el minimo global del enjambre usando Particle::operator<.
 * POR QUE existe: Centraliza la gestion del estado colectivo del enjambre.
 * REQUISITO: Arquitectura modular + RAII.
 * RESPONSABLE: Integrante A.
 */

#include "pso/core/Swarm.hpp"
#include "pso/errors/Exceptions.hpp"

#include <algorithm>
#include <utility>

namespace pso {

Swarm::Swarm(const PSOConfig& config, const ObjectiveFunction& fn)
    : gbestPosition_(config.dimensions),
      totalEvaluations_(config.numParticles) {
    config.validate();
    const auto domain = fn.bounds();
    if (domain.first >= domain.second) {
        throw InvalidParameterException("Dominio invalido en ObjectiveFunction::bounds()");
    }

    particles_.reserve(config.numParticles);
    for (std::size_t i = 0; i < config.numParticles; ++i) {
        particles_.emplace_back(i,
                                config.dimensions,
                                domain.first,
                                domain.second,
                                config.vMaxFraction,
                                config.seed,
                                fn);
    }

    updateGlobalBest();
}

Swarm::Swarm(std::vector<Particle> particles,
             Vec<double> gbestPosition,
             double gbestFitness,
             std::size_t totalEvaluations)
    : particles_(std::move(particles)),
      gbestPosition_(std::move(gbestPosition)),
      gbestFitness_(gbestFitness),
      totalEvaluations_(totalEvaluations) {}

void Swarm::updateGlobalBest() {
    if (particles_.empty()) {
        return;
    }
    const auto bestIt = std::min_element(particles_.begin(), particles_.end());
    if (bestIt->pbestFitness() < gbestFitness_) {
        gbestFitness_ = bestIt->pbestFitness();
        gbestPosition_ = bestIt->pbestPosition();
    }
}

void Swarm::applyGlobalBestCandidate(std::size_t particleIndex) {
    if (particleIndex >= particles_.size()) {
        return;
    }
    const Particle& candidate = particles_[particleIndex];
    if (candidate.pbestFitness() < gbestFitness_) {
        gbestFitness_ = candidate.pbestFitness();
        gbestPosition_ = candidate.pbestPosition();
    }
}

} // namespace pso
