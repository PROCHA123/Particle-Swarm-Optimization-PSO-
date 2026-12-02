#pragma once

/**
 * @file Rosenbrock.hpp
 * @brief Funcion objetivo de Rosenbrock (valle estrecho y curvo, no separable).
 *
 * QUE hace: Implementa f(x) = sum_{i=0}^{n-2} [100*(x_{i+1} - x_i^2)^2 + (1 - x_i)^2].
 * POR QUE existe: Evalua la capacidad del enjambre para seguir valles parabolicos estrechos
 *                 hasta el minimo global x = (1, ..., 1) con f(1,...,1) = 0.
 * REQUISITO: POO y polimorfismo + Funciones extra.
 * RESPONSABLE: Integrante B (Funciones de prueba).
 */

#include "pso/functions/ObjectiveFunction.hpp"

namespace pso {

/**
 * @brief Funcion de Rosenbrock en dominio [-5.0, 10.0]^n (n >= 2), minimo global f(1,...,1) = 0.
 */
class Rosenbrock final : public ObjectiveFunction {
public:
    double evaluate(const Vec<double>& x) const override;
    std::pair<double, double> bounds() const override;
    std::string name() const override;
};

} // namespace pso
