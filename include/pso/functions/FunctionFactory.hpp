#pragma once

/**
 * @file FunctionFactory.hpp
 * @brief Fabrica polimorfica para instanciar funciones objetivo por nombre.
 *
 * QUE hace: Crea instancias de ObjectiveFunction envueltas en std::unique_ptr a partir
 *           de una cadena (ej. "rastrigin", "sphere", "rosenbrock", "ackley").
 * POR QUE existe: Desacopla la configuracion/CLI de las clases concretas y evita new/delete
 *                 manuales al retornar std::unique_ptr (RAII).
 * REQUISITO: POO y polimorfismo + RAII sin new/delete sueltos.
 * RESPONSABLE: Integrante B (Funciones de prueba).
 */

#include "pso/functions/ObjectiveFunction.hpp"

#include <memory>
#include <string>
#include <vector>

namespace pso {

/**
 * @brief Patron Factory Method para construir funciones objetivo registradas.
 */
class FunctionFactory {
public:
    /**
     * @brief Crea la funcion objetivo correspondiente al nombre (no sensible a mayusculas).
     * @param name Nombre de la funcion: "rastrigin", "sphere", "rosenbrock" o "ackley".
     * @return Puntero inteligente exclusivo a la funcion creada.
     * @throws UnknownFunctionException si el nombre no corresponde a ninguna funcion conocida.
     */
    static std::unique_ptr<ObjectiveFunction> create(const std::string& name);

    /**
     * @brief Retorna la lista de nombres de funciones soportadas actualmente.
     */
    static std::vector<std::string> availableFunctions();
};

// TODO(equipo): Agregar nuevas funciones (Griewank, Schwefel, Michalewicz) registrandolas en FunctionFactory::create().

} // namespace pso
