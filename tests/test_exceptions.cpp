/**
 * @file test_exceptions.cpp
 * @brief Pruebas unitarias para la jerarquia de excepciones PSOException.
 *
 * QUE hace: Valida que todas las excepciones deriven de PSOException y std::runtime_error,
 *           conserven sus mensajes y almacenen metadatos (como numero de linea o dimensiones).
 * POR QUE existe: Asegura que main() pueda capturar errores por tipo especifico o por la
 *                 clase base PSOException sin abortar inesperadamente.
 * REQUISITO: Pruebas de excepciones (Fase 1).
 * RESPONSABLE: Integrante A.
 */

#include "TestMacros.hpp"
#include "pso/errors/Exceptions.hpp"

#include <iostream>
#include <stdexcept>
#include <string>

namespace pso::tests {

namespace {

void testHierarchyAndMessages() {
    try {
        throw InvalidParameterException("w debe ser positivo");
    } catch (const PSOException& ex) {
        PSO_ASSERT(std::string(ex.what()) == "w debe ser positivo");
    }

    try {
        throw DimensionMismatchException(10, 4, "Swarm::step");
    } catch (const DimensionMismatchException& ex) {
        PSO_ASSERT(ex.expected() == 10);
        PSO_ASSERT(ex.actual() == 4);
        PSO_ASSERT(std::string(ex.what()).find("Swarm::step") != std::string::npos);
    }

    try {
        throw ConfigParseException(17, "clave desconocida 'foo'");
    } catch (const ConfigParseException& ex) {
        PSO_ASSERT(ex.line() == 17);
        PSO_ASSERT(std::string(ex.what()).find("17") != std::string::npos);
    }

    try {
        throw FileFormatException("Magic number invalido");
    } catch (const std::runtime_error& ex) {
        PSO_ASSERT(std::string(ex.what()).find("Magic") != std::string::npos);
    }

    try {
        throw IOException("No se pudo abrir archivo");
    } catch (const PSOException& ex) {
        PSO_ASSERT(std::string(ex.what()).find("archivo") != std::string::npos);
    }

    try {
        throw UnknownFunctionException("griewank");
    } catch (const UnknownFunctionException& ex) {
        PSO_ASSERT(std::string(ex.what()).find("griewank") != std::string::npos);
    }
}

} // namespace

void runExceptionsTests() {
    testHierarchyAndMessages();
    std::cout << "[OK] test_exceptions: todas las pruebas pasaron.\n";
}

} // namespace pso::tests
