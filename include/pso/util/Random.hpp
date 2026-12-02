#pragma once

/**
 * @file Random.hpp
 * @brief Generador de numeros pseudoaleatorios determinista basado en std::mt19937_64.
 *
 * QUE hace: Encapsula un motor Mersenne Twister de 64 bits y distribuciones uniformes
 *           para inicializar particulas y generar r1, r2 en la ecuacion de PSO.
 * POR QUE existe: Cada particula tendra su propio objeto Random sembrado con (seed + id),
 *                 garantizando reproducibilidad exacta sin importar el numero de hilos ni
 *                 condiciones de carrera en un RNG compartido.
 * REQUISITO: Reproducibilidad determinista (Fase 2 y soporte para Fase 3/4).
 * RESPONSABLE: Integrante A / C.
 */

#include <cstdint>
#include <random>
#include <string>

namespace pso {

/**
 * @brief Envoltorio reproducible sobre std::mt19937_64.
 */
class Random {
public:
    /**
     * @brief Construye el generador con una semilla inicial.
     * @param seed Semilla de 64 bits.
     */
    explicit Random(std::uint64_t seed = 42);

    /**
     * @brief Reinicia el generador con una nueva semilla.
     * @param seed Nueva semilla.
     */
    void reseed(std::uint64_t seed);

    /**
     * @brief Genera un numero real uniforme en el intervalo [minVal, maxVal).
     * @param minVal Limite inferior.
     * @param maxVal Limite superior.
     * @throws InvalidParameterException si minVal > maxVal.
     */
    double uniform(double minVal, double maxVal);

    /**
     * @brief Genera un numero real uniforme en [0.0, 1.0) para los pesos r1 y r2 de PSO.
     */
    double unitUniform();

    /**
     * @brief Rellena un bloque contiguo con muestras independientes en [0.0, 1.0).
     * @param out Puntero al arreglo destino.
     * @param count Numero de elementos a generar.
     */
    void fillUnit(double* out, std::size_t count);

    /**
     * @brief Serializa el estado interno completo del motor PRNG (para Checkpoint).
     */
    std::string serializeState() const;

    /**
     * @brief Restaura el estado interno del motor PRNG desde una cadena guardada.
     * @throws FileFormatException si el estado serializado esta corrupto.
     */
    void deserializeState(const std::string& state);

private:
    std::mt19937_64 engine_;
};

} // namespace pso
