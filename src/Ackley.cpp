/**
 * @file Ackley.cpp
 * @brief Implementacion de la funcion objetivo de Ackley.
 *
 * QUE hace: Calcula la funcion de Ackley en R^n con minimo global f(0) = 0.
 * POR QUE existe: Provee un paisaje multimodal con mesetas exteriores planas y embudo central.
 * REQUISITO: POO y polimorfismo + Funciones extra.
 * RESPONSABLE: Integrante B (Funciones de prueba).
 */

#include "pso/functions/Ackley.hpp"
#include "pso/errors/Exceptions.hpp"

#include <cmath>
#include <cstddef>

namespace pso {

namespace {
constexpr double kTwoPi = 6.28318530717958647692;
constexpr double kEuler = 2.71828182845904523536;
} // namespace

double Ackley::evaluate(const Vec<double>& x) const {
    if (x.empty()) {
        throw InvalidParameterException("Ackley::evaluate requiere un vector de dimension >= 1");
    }
    const std::size_t n = x.size();
    const double* data = x.data();
    double sumSq = 0.0;
    double sumCos = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        const double xi = data[i];
        sumSq += xi * xi;
        sumCos += std::cos(kTwoPi * xi);
    }
    const double invN = 1.0 / static_cast<double>(n);
    const double term1 = -20.0 * std::exp(-0.2 * std::sqrt(invN * sumSq));
    const double term2 = -std::exp(invN * sumCos);
    return term1 + term2 + 20.0 + kEuler;
}

std::pair<double, double> Ackley::bounds() const {
    return {-32.768, 32.768};
}

std::string Ackley::name() const {
    return "ackley";
}

} // namespace pso
