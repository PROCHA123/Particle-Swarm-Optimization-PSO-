#pragma once

/**
 * @file Rastrigin.hpp
 * @brief Funcion objetivo de Rastrigin (multimodal, altamente no convexa).
 *
 * QUE hace: Implementa f(x) = 10n + sum_{i=0}^{n-1} [x_i^2 - 10*cos(2*pi*x_i)].
 * POR QUE existe: Es la funcion base del proyecto; posee gran cantidad de minimos locales
 *                 y un unico minimo global en x = (0, ..., 0) con f(0) = 0.
 * REQUISITO: POO y polimorfismo (derivada con override) + Funcion base Rastrigin.
 * RESPONSABLE: Integrante B (Funciones de prueba).
 */

#include "pso/functions/ObjectiveFunction.hpp"

namespace pso {

/**
 * @brief Funcion de Rastrigin en dominio [-5.12, 5.12]^n, minimo global f(0) = 0.
 */
class Rastrigin final : public ObjectiveFunction {
public:
    double evaluate(const Vec<double>& x) const override;
    std::pair<double, double> bounds() const override;
    std::string name() const override;
};

} // namespace pso
