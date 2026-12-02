#pragma once

/**
 * @file ObjectiveFunction.hpp
 * @brief Interfaz abstracta para funciones objetivo a minimizar con PSO.
 *
 * QUE hace: Define el contrato polimorfico que toda funcion de prueba o problema
 *           de optimizacion debe cumplir (evaluacion, limites del dominio y nombre).
 * POR QUE existe: Permite que los algoritmos PSO (secuencial y paralelo) trabajen
 *                 contra una abstraccion sin acoplarse a una funcion matematica concreta.
 * REQUISITO: POO y polimorfismo (clase base abstracta con destructor virtual).
 * RESPONSABLE: Integrante B (Funciones de prueba).
 */

#include "pso/core/Vec.hpp"

#include <string>
#include <utility>

namespace pso {

/**
 * @brief Clase base abstracta para funciones de optimizacion continua f: R^n -> R.
 */
class ObjectiveFunction {
public:
    /**
     * @brief Destructor virtual por defecto para permitir eliminacion polimorfica segura.
     */
    virtual ~ObjectiveFunction() = default;

    /**
     * @brief Evalua la funcion objetivo en el vector de posicion x.
     * @param x Vector de variables de decision (dimension >= 1).
     * @return Valor escalar f(x) a minimizar.
     * @throws InvalidParameterException si x esta vacio o no cumple la dimension minima.
     */
    virtual double evaluate(const Vec<double>& x) const = 0;

    /**
     * @brief Retorna el intervalo [min, max] simetrico o recomendado por coordenada.
     * @return Par {limiteInferior, limiteSuperior}.
     */
    virtual std::pair<double, double> bounds() const = 0;

    /**
     * @brief Retorna el nombre identificador de la funcion (ej. "rastrigin").
     */
    virtual std::string name() const = 0;
};

// TODO(equipo): Si se desean dominios asimetricos por dimension, extender con bounds(std::size_t dim).

} // namespace pso
