#pragma once

/**
 * @file Result.hpp
 * @brief Estructura de resultado final de una corrida de optimizacion PSO.
 *
 * QUE hace: Encapsula la mejor posicion encontrada, su fitness, iteraciones completadas,
 *           evaluaciones totales, tiempo de ejecucion e historial de convergencia.
 * POR QUE existe: Permite devolver de forma limpia y uniforme todo el resumen de una
 *                 optimizacion tanto desde SequentialPSO como desde ParallelPSO.
 * REQUISITO: Sobrecarga de operadores (<<) + Arquitectura de Optimizer.
 * RESPONSABLE: Integrante A.
 */

#include "pso/core/Vec.hpp"

#include <cstddef>
#include <limits>
#include <ostream>
#include <vector>

namespace pso {

/**
 * @brief Resultado devuelto por Optimizer::run().
 */
struct Result {
    Vec<double> bestPosition;
    double bestFitness = std::numeric_limits<double>::infinity();
    std::size_t iterationsCompleted = 0;
    std::size_t totalEvaluations = 0;
    double elapsedSeconds = 0.0;
    std::vector<double> convergenceHistory;

    /**
     * @brief Imprime un resumen claro del resultado obtenido.
     */
    friend std::ostream& operator<<(std::ostream& os, const Result& result);
};

} // namespace pso
