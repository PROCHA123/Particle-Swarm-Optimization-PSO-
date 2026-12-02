#pragma once

/**
 * @file PSOConfig.hpp
 * @brief Estructura de configuracion y validacion de hiperparametros para PSO.
 *
 * QUE hace: Almacena los parametros del algoritmo (funcion, particulas, dimensiones,
 *           iteraciones, w, c1, c2, hilos, semilla, topologia, ruta de log), valida
 *           invariantes y sobrecarga operator<< para impresion legible.
 * POR QUE existe: Evita funciones con listas largas de argumentos sueltos y centraliza
 *                 la validacion de parametros antes de ejecutar el enjambre.
 * REQUISITO: Sobrecarga de operadores (<<) + Excepciones (validacion de parametros).
 * RESPONSABLE: Integrante A / D.
 */

#include <cstddef>
#include <cstdint>
#include <ostream>
#include <string>

namespace pso {

/**
 * @brief Parametros completos de una corrida de Particle Swarm Optimization.
 */
struct PSOConfig {
    std::string functionName = "rastrigin";
    std::size_t numParticles = 500;
    std::size_t dimensions = 10;
    std::size_t maxIterations = 1000;

    // Coeficientes estandar de Clerc-Kennedy (garantizan buena contraccion/estabilidad)
    double w = 0.729;
    double c1 = 1.49445;
    double c2 = 1.49445;

    // Fraccion del rango del dominio usada para acotar la velocidad maxima ([-vMax, +vMax])
    double vMaxFraction = 0.5;

    std::size_t numThreads = 1;
    std::uint64_t seed = 42;
    std::string topology = "global";

    std::string logFile;
    std::size_t logInterval = 100;

    /**
     * @brief Verifica que todos los hiperparametros sean validos y consistentes.
     * @throws InvalidParameterException si algun parametro esta fuera de rango.
     */
    void validate() const;

    /**
     * @brief Imprime la configuracion en formato legible para consola o logs.
     */
    friend std::ostream& operator<<(std::ostream& os, const PSOConfig& config);
};

// TODO(equipo): Agregar tolerancia de parada temprana (ej. targetFitness o stagnationIters) cuando se requiera.

} // namespace pso
