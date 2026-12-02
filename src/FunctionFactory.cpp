/**
 * @file FunctionFactory.cpp
 * @brief Implementacion de FunctionFactory para crear funciones objetivo por nombre.
 *
 * QUE hace: Normaliza el nombre recibido a minusculas e instancia la clase derivada
 *           correspondiente dentro de un std::unique_ptr<ObjectiveFunction>.
 * POR QUE existe: Centraliza el registro de funciones y lanza UnknownFunctionException
 *                 ante nombres no validos sin acoplar el resto del codigo a clases concretas.
 * REQUISITO: POO y polimorfismo + Excepciones.
 * RESPONSABLE: Integrante B (Funciones de prueba).
 */

#include "pso/functions/FunctionFactory.hpp"
#include "pso/errors/Exceptions.hpp"
#include "pso/functions/Ackley.hpp"
#include "pso/functions/Rastrigin.hpp"
#include "pso/functions/Rosenbrock.hpp"
#include "pso/functions/Sphere.hpp"

#include <algorithm>
#include <cctype>

namespace pso {

namespace {

std::string toLowerAscii(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return text;
}

} // namespace

std::unique_ptr<ObjectiveFunction> FunctionFactory::create(const std::string& name) {
    const std::string key = toLowerAscii(name);
    if (key == "rastrigin") {
        return std::make_unique<Rastrigin>();
    }
    if (key == "sphere") {
        return std::make_unique<Sphere>();
    }
    if (key == "rosenbrock") {
        return std::make_unique<Rosenbrock>();
    }
    if (key == "ackley") {
        return std::make_unique<Ackley>();
    }
    throw UnknownFunctionException(name);
}

std::vector<std::string> FunctionFactory::availableFunctions() {
    return {"rastrigin", "sphere", "rosenbrock", "ackley"};
}

} // namespace pso
