/**
 * @file Topology.cpp
 * @brief Implementacion de GlobalTopology, RingTopology y TopologyFactory.
 *
 * QUE hace: Resuelve la mejor posicion vecinal para cada particula en O(1).
 * POR QUE existe: Mantiene la logica de vecindad encapsulada y extensible.
 * REQUISITO: POO y polimorfismo.
 * RESPONSABLE: Integrante B.
 */

#include "pso/topology/Topology.hpp"
#include "pso/errors/Exceptions.hpp"

#include <algorithm>
#include <cctype>

namespace pso {

namespace {

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

} // namespace

const Vec<double>& GlobalTopology::bestNeighborPosition(const Swarm& swarm,
                                                        std::size_t /*particleIndex*/) const {
    return swarm.gbestPosition();
}

std::string GlobalTopology::name() const {
    return "global";
}

const Vec<double>& RingTopology::bestNeighborPosition(const Swarm& swarm,
                                                      std::size_t particleIndex) const {
    const std::size_t n = swarm.size();
    if (n == 0) {
        throw InvalidParameterException("RingTopology: el enjambre esta vacio");
    }
    if (particleIndex >= n) {
        throw InvalidParameterException("RingTopology: indice de particula fuera de rango");
    }
    if (n == 1) {
        return swarm.particle(0).pbestPosition();
    }

    const std::size_t left = (particleIndex + n - 1) % n;
    const std::size_t right = (particleIndex + 1) % n;

    std::size_t bestIdx = particleIndex;
    if (swarm.particle(left) < swarm.particle(bestIdx)) {
        bestIdx = left;
    }
    if (swarm.particle(right) < swarm.particle(bestIdx)) {
        bestIdx = right;
    }
    return swarm.particle(bestIdx).pbestPosition();
}

std::string RingTopology::name() const {
    return "ring";
}

std::unique_ptr<Topology> TopologyFactory::create(const std::string& name) {
    const std::string key = toLower(name);
    if (key == "global") {
        return std::make_unique<GlobalTopology>();
    }
    if (key == "ring") {
        return std::make_unique<RingTopology>();
    }
    throw InvalidParameterException(
        "Topologia desconocida '" + name + "'. Opciones validas: global, ring");
}

} // namespace pso
