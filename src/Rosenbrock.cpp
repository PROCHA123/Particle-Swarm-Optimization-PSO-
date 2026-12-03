/**
 * @file Rosenbrock.cpp
 * @brief Implementacion de la funcion objetivo de Rosenbrock.
 *
 * QUE hace: Calcula f(x) = sum_{i=0}^{n-2} [100*(x_{i+1} - x_i^2)^2 + (1 - x_i)^2].
 * POR QUE existe: Evalua convergencia en valles curvos no separables; requiere dimension >= 2.
 * REQUISITO: POO y polimorfismo + Funciones extra.
 * RESPONSABLE: Integrante B (Funciones de prueba).
 */

#include "pso/functions/Rosenbrock.hpp"
#include "pso/errors/Exceptions.hpp"

#include <cstddef>

namespace pso {

double Rosenbrock::evaluate(const Vec<double>& x) const {
    if (x.size() < 2) {
        throw InvalidParameterException("Rosenbrock::evaluate requiere dimension >= 2");
    }
    double sum = 0.0;
    const double* data = x.data();
    const std::size_t n = x.size();
    for (std::size_t i = 0; i + 1 < n; ++i) {
        const double xi = data[i];
        const double xNext = data[i + 1];
        const double diff1 = xNext - xi * xi;
        const double diff2 = 1.0 - xi;
        sum += 100.0 * diff1 * diff1 + diff2 * diff2;
    }
    return sum;
}

std::pair<double, double> Rosenbrock::bounds() const {
    return {-5.0, 10.0};
}

std::string Rosenbrock::name() const {
    return "rosenbrock";
}

} // namespace pso
