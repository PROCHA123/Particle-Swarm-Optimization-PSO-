/**
 * @file PSOConfig.cpp
 * @brief Implementacion de la validacion e impresion de PSOConfig.
 *
 * QUE hace: Valida rangos positivos y finitos de w, c1, c2, particulas, dimensiones,
 *           iteraciones, hilos y topologia; formatea la salida para operator<<.
 * POR QUE existe: Garantiza que ninguna configuracion invalida llegue al enjambre y
 *                 produzca divisiones por cero, NaN o bucles infinitos.
 * REQUISITO: Excepciones (validacion) + Sobrecarga de operadores (<<).
 * RESPONSABLE: Integrante A / D.
 */

#include "pso/core/PSOConfig.hpp"
#include "pso/errors/Exceptions.hpp"

#include <cmath>

namespace pso {

void PSOConfig::validate() const {
    if (functionName.empty()) {
        throw InvalidParameterException("El nombre de la funcion objetivo no puede estar vacio");
    }
    if (numParticles == 0) {
        throw InvalidParameterException("El numero de particulas debe ser > 0");
    }
    if (dimensions == 0) {
        throw InvalidParameterException("La dimension del problema debe ser > 0");
    }
    if (maxIterations == 0) {
        throw InvalidParameterException("El numero de iteraciones debe ser > 0");
    }
    if (!std::isfinite(w) || w <= 0.0 || w > 2.0) {
        throw InvalidParameterException("El factor de inercia 'w' debe estar en el rango (0, 2]");
    }
    if (!std::isfinite(c1) || c1 <= 0.0 || c1 > 4.0) {
        throw InvalidParameterException("El coeficiente cognitivo 'c1' debe estar en el rango (0, 4]");
    }
    if (!std::isfinite(c2) || c2 <= 0.0 || c2 > 4.0) {
        throw InvalidParameterException("El coeficiente social 'c2' debe estar en el rango (0, 4]");
    }
    if (!std::isfinite(vMaxFraction) || vMaxFraction <= 0.0 || vMaxFraction > 1.0) {
        throw InvalidParameterException("vMaxFraction debe estar en el rango (0, 1]");
    }
    if (numThreads < 1) {
        throw InvalidParameterException("El numero de hilos debe ser >= 1");
    }
    if (topology != "global" && topology != "ring") {
        throw InvalidParameterException(
            "Topologia invalida '" + topology + "'. Valores soportados: 'global', 'ring'");
    }
}

std::ostream& operator<<(std::ostream& os, const PSOConfig& config) {
    os << "=== Configuracion PSO ===\n"
       << "  Funcion      : " << config.functionName << "\n"
       << "  Particulas   : " << config.numParticles << "\n"
       << "  Dimension    : " << config.dimensions << "\n"
       << "  Iteraciones  : " << config.maxIterations << "\n"
       << "  Parametros   : w=" << config.w << ", c1=" << config.c1 << ", c2=" << config.c2
       << ", vMaxFrac=" << config.vMaxFraction << "\n"
       << "  Topologia    : " << config.topology << "\n"
       << "  Hilos        : " << config.numThreads << "\n"
       << "  Semilla      : " << config.seed << "\n";
    if (!config.logFile.empty()) {
        os << "  Log binario  : " << config.logFile << "\n";
    }
    return os;
}

} // namespace pso
