/**
 * @file Sphere.cpp
 * @brief Implementacion de la funcion objetivo Sphere.
 *
 * QUE hace: Calcula f(x) = sum(x_i^2) y define su dominio recomendado [-5.12, 5.12].
 * POR QUE existe: Sirve como prueba base unimodal de referencia para el optimizador.
 * REQUISITO: POO y polimorfismo + Funciones extra.
 * RESPONSABLE: Integrante B (Funciones de prueba).
 */

#include "pso/functions/Sphere.hpp"
#include "pso/errors/Exceptions.hpp"

#include <cstddef>

namespace pso {

double Sphere::evaluate(const Vec<double>& x) const {
    if (x.empty()) {
        throw InvalidParameterException("Sphere::evaluate requiere un vector de dimension >= 1");
    }
    double sum = 0.0;
    const double* data = x.data();
    const std::size_t n = x.size();
    for (std::size_t i = 0; i < n; ++i) {
        sum += data[i] * data[i];
    }
    return sum;
}

std::pair<double, double> Sphere::bounds() const {
    return {-5.12, 5.12};
}

std::string Sphere::name() const {
    return "sphere";
}

} // namespace pso
