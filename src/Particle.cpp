/**
 * @file Particle.cpp
 * @brief Implementacion de la dinamica y operadores de Particle.
 *
 * QUE hace: Inicializa posicion/velocidad aleatorias, ejecuta la ecuacion de movimiento
 *           de PSO con acotamiento de velocidad/dominio y sobrecarga < y <<.
 * POR QUE existe: Mantiene la formula matematica legible y garantiza que cada particula
 *                 solo escriba sobre su propio estado durante step().
 * REQUISITO: Sobrecarga de operadores + Modelo sincrono reproducible.
 * RESPONSABLE: Integrante A.
 */

#include "pso/core/Particle.hpp"

#include <algorithm>
#include <iomanip>
#include <utility>

namespace pso {

Particle::Particle(std::size_t id,
                   std::size_t dimensions,
                   double lowerBound,
                   double upperBound,
                   double vMaxFraction,
                   std::uint64_t baseSeed,
                   const ObjectiveFunction& fn)
    : id_(id),
      position_(dimensions),
      velocity_(dimensions),
      pbestPosition_(dimensions),
      r1_(dimensions),
      r2_(dimensions),
      // Cada particula recibe semilla unica (baseSeed + id) para independencia total entre hilos
      rng_(baseSeed + static_cast<std::uint64_t>(id)) {
    const double span = upperBound - lowerBound;
    const double vInitMax = 0.1 * vMaxFraction * span;

    for (std::size_t d = 0; d < dimensions; ++d) {
        position_[d] = rng_.uniform(lowerBound, upperBound);
        velocity_[d] = rng_.uniform(-vInitMax, vInitMax);
    }

    fitness_ = fn.evaluate(position_);
    pbestFitness_ = fitness_;
    pbestPosition_ = position_;
}

Particle::Particle(std::size_t id,
                   Vec<double> position,
                   Vec<double> velocity,
                   Vec<double> pbestPosition,
                   double fitness,
                   double pbestFitness,
                   const std::string& rngState)
    : id_(id),
      position_(std::move(position)),
      velocity_(std::move(velocity)),
      pbestPosition_(std::move(pbestPosition)),
      r1_(position_.size()),
      r2_(position_.size()),
      fitness_(fitness),
      pbestFitness_(pbestFitness),
      rng_(0) {
    rng_.deserializeState(rngState);
}

void Particle::step(const Vec<double>& socialBest,
                    const PSOConfig& config,
                    double lowerBound,
                    double upperBound,
                    const ObjectiveFunction& fn) {
    // Generamos pesos aleatorios independientes en [0, 1) por cada dimension
    rng_.fillUnit(r1_.data(), r1_.size());
    rng_.fillUnit(r2_.data(), r2_.size());

    // Ecuacion matematica de PSO escrita directamente con los operadores de Vec<double>:
    // v = w*v + c1*r1*(pbest - x) + c2*r2*(gbest - x)
    velocity_ = config.w * velocity_
              + config.c1 * r1_ * (pbestPosition_ - position_)
              + config.c2 * r2_ * (socialBest - position_);

    const double vMax = config.vMaxFraction * (upperBound - lowerBound);
    const std::size_t dims = position_.size();
    double* velData = velocity_.data();
    double* posData = position_.data();

    // Acotamiento de velocidad y posicion (x = x + v) dentro del dominio valido
    for (std::size_t d = 0; d < dims; ++d) {
        velData[d] = std::max(-vMax, std::min(vMax, velData[d]));
        posData[d] += velData[d];

        if (posData[d] < lowerBound) {
            posData[d] = lowerBound;
            velData[d] = 0.0; // Absorcion en frontera para evitar rebotes infinitos
        } else if (posData[d] > upperBound) {
            posData[d] = upperBound;
            velData[d] = 0.0;
        }
    }

    fitness_ = fn.evaluate(position_);
}

bool Particle::commitPersonalBest() {
    if (fitness_ < pbestFitness_) {
        pbestFitness_ = fitness_;
        pbestPosition_ = position_;
        return true;
    }
    return false;
}

bool Particle::operator<(const Particle& other) const noexcept {
    return pbestFitness_ < other.pbestFitness_;
}

std::ostream& operator<<(std::ostream& os, const Particle& particle) {
    const auto oldFlags = os.flags();
    const auto oldPrec = os.precision();

    os << "Particle#" << particle.id_
       << " [fitness=" << std::scientific << std::setprecision(4) << particle.fitness_
       << ", pbest=" << particle.pbestFitness_
       << ", x=" << particle.position_ << "]";

    os.flags(oldFlags);
    os.precision(oldPrec);
    return os;
}

} // namespace pso
