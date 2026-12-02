#pragma once

/**
 * @file Ackley.hpp
 * @brief Funcion objetivo de Ackley (multimodal con meseta exterior y pozo central pronunciado).
 *
 * QUE hace: Implementa la funcion clasica de Ackley en R^n con minimo global f(0) = 0.
 * POR QUE existe: Combina multiples minimos locales con un embudo central profundo,
 *                 complementando a Rastrigin y Rosenbrock en pruebas de optimizacion.
 * REQUISITO: POO y polimorfismo + Funciones extra.
 * RESPONSABLE: Integrante B (Funciones de prueba).
 */

#include "pso/functions/ObjectiveFunction.hpp"

namespace pso {

/**
 * @brief Funcion de Ackley en dominio [-32.768, 32.768]^n, minimo global f(0) = 0.
 */
class Ackley final : public ObjectiveFunction {
public:
    double evaluate(const Vec<double>& x) const override;
    std::pair<double, double> bounds() const override;
    std::string name() const override;
};

} // namespace pso
