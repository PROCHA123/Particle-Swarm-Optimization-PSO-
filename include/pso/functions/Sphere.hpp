#pragma once

/**
 * @file Sphere.hpp
 * @brief Funcion objetivo Sphere (convexa, unimodal, separable).
 *
 * QUE hace: Implementa f(x) = sum_{i=0}^{n-1} x_i^2.
 * POR QUE existe: Sirve como referencia basica para validar la convergencia rapida de PSO
 *                 antes de probar funciones multimodales mas dificiles.
 * REQUISITO: POO y polimorfismo + Funciones extra.
 * RESPONSABLE: Integrante B (Funciones de prueba).
 */

#include "pso/functions/ObjectiveFunction.hpp"

namespace pso {

/**
 * @brief Funcion Sphere en dominio [-5.12, 5.12]^n, minimo global f(0) = 0.
 */
class Sphere final : public ObjectiveFunction {
public:
    double evaluate(const Vec<double>& x) const override;
    std::pair<double, double> bounds() const override;
    std::string name() const override;
};

} // namespace pso
