#pragma once

/**
 * @file Particle.hpp
 * @brief Representacion de una particula individual en el enjambre PSO.
 *
 * QUE hace: Mantiene la posicion x, velocidad v, mejor posicion personal (pbest),
 *           fitness actual, mejor fitness personal y un generador Random propio.
 * POR QUE existe: Encapsula la dinamica de cada agente y aisla su RNG (sembrado con
 *                 seed + id) para lograr ejecucion paralela 100% reproducible.
 * REQUISITO: Sobrecarga de operadores (Particle::operator<, <<) + Reproducibilidad.
 * RESPONSABLE: Integrante A.
 */

#include "pso/core/PSOConfig.hpp"
#include "pso/core/Vec.hpp"
#include "pso/functions/ObjectiveFunction.hpp"
#include "pso/util/Random.hpp"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <ostream>
#include <string>

namespace pso {

/**
 * @brief Particula del algoritmo Particle Swarm Optimization.
 */
class Particle {
public:
    /**
     * @brief Inicializa la particula dentro del dominio de la funcion objetivo y la evalua.
     * @param id Identificador unico [0, numParticles).
     * @param dimensions Dimension del espacio de busqueda.
     * @param lowerBound Limite inferior del dominio por coordenada.
     * @param upperBound Limite superior del dominio por coordenada.
     * @param vMaxFraction Fraccion del ancho del dominio usada como velocidad maxima.
     * @param baseSeed Semilla global; la particula usa (baseSeed + id) para su RNG.
     * @param fn Funcion objetivo para evaluar el fitness inicial.
     */
    Particle(std::size_t id,
             std::size_t dimensions,
             double lowerBound,
             double upperBound,
             double vMaxFraction,
             std::uint64_t baseSeed,
             const ObjectiveFunction& fn);

    /**
     * @brief Constructor directo de estado (util para restaurar desde Checkpoint).
     */
    Particle(std::size_t id,
             Vec<double> position,
             Vec<double> velocity,
             Vec<double> pbestPosition,
             double fitness,
             double pbestFitness,
             const std::string& rngState);

    /**
     * @brief Actualiza velocidad y posicion usando la ecuacion canonica de PSO y evalua fn.
     *
     * Nota de sincronia: No modifica pbestPosition_ todavia si se separa la fase de
     * compromiso; aqui actualiza velocity_, position_ y fitness_ y registra si hay
     * nuevo mejor personal mediante commitPersonalBest() o directamente segun el modo.
     * Para garantizar modelo sincrono identico entre secuencial y paralelo incluso con
     * RingTopology, el bucle principal primero calcula socialBest, luego llama step()
     * y finalmente commitPersonalBest().
     *
     * @param socialBest Mejor posicion de la vecindad (gbest o lbest de la iteracion previa).
     * @param config Hiperparametros (w, c1, c2, vMaxFraction).
     * @param lowerBound Limite inferior del dominio.
     * @param upperBound Limite superior del dominio.
     * @param fn Funcion objetivo a minimizar.
     */
    void step(const Vec<double>& socialBest,
              const PSOConfig& config,
              double lowerBound,
              double upperBound,
              const ObjectiveFunction& fn);

    /**
     * @brief Actualiza pbest si el fitness actual mejoro respecto a pbestFitness_.
     * @return true si mejoro pbest, false en caso contrario.
     */
    bool commitPersonalBest();

    std::size_t id() const noexcept { return id_; }
    const Vec<double>& position() const noexcept { return position_; }
    const Vec<double>& velocity() const noexcept { return velocity_; }
    const Vec<double>& pbestPosition() const noexcept { return pbestPosition_; }
    double fitness() const noexcept { return fitness_; }
    double pbestFitness() const noexcept { return pbestFitness_; }
    std::string rngState() const { return rng_.serializeState(); }

    /**
     * @brief Compara dos particulas por su mejor fitness personal (pbestFitness).
     *
     * Permite ordenar o encontrar el minimo con algoritmos estandar como std::min_element.
     */
    bool operator<(const Particle& other) const noexcept;

    /**
     * @brief Imprime un resumen legible de la particula (id, fitness, pbestFitness, posicion).
     */
    friend std::ostream& operator<<(std::ostream& os, const Particle& particle);

private:
    std::size_t id_ = 0;
    Vec<double> position_;
    Vec<double> velocity_;
    Vec<double> pbestPosition_;
    // Buffers reutilizables para los vectores aleatorios r1 y r2 por dimension (evitan realocar en cada paso)
    Vec<double> r1_;
    Vec<double> r2_;
    double fitness_ = std::numeric_limits<double>::infinity();
    double pbestFitness_ = std::numeric_limits<double>::infinity();
    Random rng_;
};

} // namespace pso
