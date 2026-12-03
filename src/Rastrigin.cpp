/**
 * @file Rastrigin.cpp
 * @brief Implementacion de la funcion objetivo de Rastrigin.
 *
 * QUE hace: Calcula f(x) = 10n + sum[x_i^2 - 10*cos(2*pi*x_i)] y define su dominio.
 * POR QUE existe: Separa la implementacion matematica del header para agilizar compilacion.
 * REQUISITO: POO y polimorfismo + Funcion base Rastrigin.
 * RESPONSABLE: Integrante B (Funciones de prueba).
 */

#include "pso/functions/Rastrigin.hpp"
#include "pso/errors/Exceptions.hpp"

#include <cmath>
#include <cstddef>

namespace pso {

namespace {
constexpr double kTwoPi = 6.28318530717958647692;
} // namespace

double Rastrigin::evaluate(const Vec<double>& x) const {
    if (x.empty()) {
        throw InvalidParameterException("Rastrigin::evaluate requiere un vector de dimension >= 1");
    }
    const std::size_t n = x.size();
    double sum = 10.0 * static_cast<double>(n);
    const double* data = x.data();
    for (std::size_t i = 0; i < n; ++i) {
        const double xi = data[i];
        sum += (xi * xi) - 10.0 * std::cos(kTwoPi * xi);
    }
    return sum;
}

std::pair<double, double> Rastrigin::bounds() const {
    return {-5.12, 5.12};
}

std::string Rastrigin::name() const {
    return "rastrigin";
}

} // namespace pso
