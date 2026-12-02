#pragma once

/**
 * @file Topology.hpp
 * @brief Jerarquia de topologias de vecindad para comunicacion entre particulas.
 *
 * QUE hace: Define la interfaz abstracta Topology y sus implementaciones concretas
 *           GlobalTopology (estrella/gbest) y RingTopology (anillo/lbest).
 * POR QUE existe: Permite cambiar la conectividad social del enjambre sin modificar
 *                 los algoritmos SequentialPSO ni ParallelPSO (patron Strategy).
 * REQUISITO: POO y polimorfismo (Topology abstracta + GlobalTopology + RingTopology).
 * RESPONSABLE: Integrante B.
 */

#include "pso/core/Swarm.hpp"
#include "pso/core/Vec.hpp"

#include <cstddef>
#include <memory>
#include <string>

namespace pso {

/**
 * @brief Interfaz abstracta que determina la mejor posicion en la vecindad de una particula.
 */
class Topology {
public:
    virtual ~Topology() = default;

    /**
     * @brief Dado el indice de una particula, retorna la mejor posicion conocida en su vecindad.
     * @param swarm Estado actual del enjambre.
     * @param particleIndex Indice de la particula consultada.
     * @return Referencia constante al vector pbest/gbest de referencia.
     */
    virtual const Vec<double>& bestNeighborPosition(const Swarm& swarm,
                                                    std::size_t particleIndex) const = 0;

    /**
     * @brief Nombre de la topologia ("global" o "ring").
     */
    virtual std::string name() const = 0;
};

/**
 * @brief Topologia global (estrella): todas las particulas siguen al mejor global (gbest).
 */
class GlobalTopology final : public Topology {
public:
    const Vec<double>& bestNeighborPosition(const Swarm& swarm,
                                            std::size_t particleIndex) const override;
    std::string name() const override;
};

/**
 * @brief Topologia en anillo (lbest, k=1 a cada lado): cada particula consulta a (i-1, i, i+1).
 */
class RingTopology final : public Topology {
public:
    const Vec<double>& bestNeighborPosition(const Swarm& swarm,
                                            std::size_t particleIndex) const override;
    std::string name() const override;
};

/**
 * @brief Fabrica auxiliar para instanciar una topologia a partir de su nombre.
 */
class TopologyFactory {
public:
    /**
     * @brief Crea GlobalTopology ("global") o RingTopology ("ring").
     * @throws InvalidParameterException si el nombre de topologia no existe.
     */
    static std::unique_ptr<Topology> create(const std::string& name);
};

// TODO(equipo): Implementar VonNeumannTopology (malla 2D) o RandomTopology para mejorar exploracion multimodal.

} // namespace pso
