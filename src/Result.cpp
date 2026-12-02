/**
 * @file Result.cpp
 * @brief Implementacion del operador de impresion operator<< para Result.
 *
 * QUE hace: Formatea el mejor fitness, la posicion optima (acortando si la dimension
 *           es muy grande), las evaluaciones realizadas y el tiempo transcurrido.
 * POR QUE existe: Mantiene la presentacion de resultados consistente entre pruebas y CLI.
 * REQUISITO: Sobrecarga de operadores (<<).
 * RESPONSABLE: Integrante A.
 */

#include "pso/core/Result.hpp"

#include <iomanip>

namespace pso {

std::ostream& operator<<(std::ostream& os, const Result& result) {
    const auto oldFlags = os.flags();
    const auto oldPrec = os.precision();

    os << "=== Resultado PSO ===\n"
       << "  Mejor fitness : " << std::scientific << std::setprecision(6) << result.bestFitness << "\n"
       << "  Iteraciones   : " << result.iterationsCompleted << "\n"
       << "  Evaluaciones  : " << result.totalEvaluations << "\n"
       << "  Tiempo (s)    : " << std::fixed << std::setprecision(4) << result.elapsedSeconds << "\n"
       << "  Mejor pos     : ";

    if (result.bestPosition.size() <= 10) {
        os << result.bestPosition;
    } else {
        os << '[';
        for (std::size_t i = 0; i < 5; ++i) {
            if (i > 0) {
                os << ", ";
            }
            os << result.bestPosition[i];
        }
        os << ", ... (" << result.bestPosition.size() << " dims)]";
    }
    os << "\n";

    os.flags(oldFlags);
    os.precision(oldPrec);
    return os;
}

} // namespace pso
